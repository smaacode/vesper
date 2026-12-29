#include "app/System.h"

#include <objbase.h>
#include <shobjidl.h>

#include "app/Com.h"

namespace sys {

void Harden() {
    // Les DLL ne viennent plus que de System32 : ni le dossier du programme, ni le dossier courant.
    // Celles qui sont liées directement à l'exécutable font toutes partie des « KnownDLLs » de
    // Windows ; les autres (Direct2D, DirectWrite, DWM, WinMM) passent par Library().
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetDllDirectoryW(L"");

    // Un tas corrompu arrête le programme au lieu de laisser une faille exploitable.
    HeapSetInformation(nullptr, HeapEnableTerminationOnCorruption, nullptr, 0);

    // Aucune DLL depuis un partage réseau ou un emplacement à faible niveau de confiance.
    PROCESS_MITIGATION_IMAGE_LOAD_POLICY images{};
    images.NoRemoteImages = 1;
    images.NoLowMandatoryLabelImages = 1;
    images.PreferSystem32Images = 1;
    SetProcessMitigationPolicy(ProcessImageLoadPolicy, &images, sizeof images);
}

HMODULE Library(const wchar_t* name) { return LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); }

Blob Resource(int id) {
    const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10) /* RT_RCDATA */);
    const HGLOBAL loaded = resource ? LoadResource(nullptr, resource) : nullptr;
    const void* bytes = loaded ? LockResource(loaded) : nullptr;
    return bytes ? Blob{bytes, SizeofResource(nullptr, resource)} : Blob{};
}

std::string ResourceText(int id) {
    const Blob blob = Resource(id);
    return {static_cast<const char*>(blob.bytes), blob.size};
}

// Démarré une seule fois, puis gardé jusqu'à la fin du programme.
bool StartCom() {
    static const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    return SUCCEEDED(com);
}

bool PrefersLightTheme() {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light != 0;
}

bool PrefersFrench() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH; }

// ---------------------------------------------------------------- choix d'un fichier

namespace {

constexpr wchar_t kPattern[] = L"*.strafe";

bool Choose(HWND owner, REFCLSID dialogClass, const std::wstring* name, const std::wstring* types, UINT count,
            FileChoice& choice) {
    Com<IFileDialog> dialog;
    if (!StartCom() || FAILED(CoCreateInstance(dialogClass, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IFileDialog),
                                               reinterpret_cast<void**>(dialog.Out()))))
        return false;
    COMDLG_FILTERSPEC filters[2] = {};
    for (UINT i = 0; i < count; ++i) filters[i] = {types[i].c_str(), kPattern};
    dialog->SetFileTypes(count, filters);
    dialog->SetDefaultExtension(L"strafe");
    if (name) dialog->SetFileName(name->c_str());
    FILEOPENDIALOGOPTIONS options = 0;
    dialog->GetOptions(&options);
    // Le fichier choisi n'est pas ajouté aux documents récents de Windows.
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_DONTADDTORECENT | FOS_NOCHANGEDIR);
    Com<IShellItem> item;
    PWSTR path = nullptr;
    UINT type = 1;
    if (FAILED(dialog->Show(owner)) || FAILED(dialog->GetResult(item.Out())) ||
        FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
        return false;
    dialog->GetFileTypeIndex(&type);
    choice = {path, int(type) - 1};
    CoTaskMemFree(path);
    return true;
}

}  // namespace

bool ChooseFileToOpen(HWND owner, const std::wstring& type, FileChoice& choice) {
    return Choose(owner, CLSID_FileOpenDialog, nullptr, &type, 1, choice);
}

bool ChooseFileToSave(HWND owner, const std::wstring& name, const std::wstring (&types)[2], FileChoice& choice) {
    return Choose(owner, CLSID_FileSaveDialog, &name, types, 2, choice);
}

// ---------------------------------------------------------------- presse-papiers et texte

std::wstring ReadClipboard(HWND owner) {
    std::wstring text;
    if (!OpenClipboard(owner)) return text;
    if (const HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
        if (const auto* content = static_cast<const wchar_t*>(GlobalLock(data))) {
            const size_t limit = GlobalSize(data) / sizeof(wchar_t);
            size_t length = 0;
            while (length < limit && length < 4096 && content[length]) ++length;
            text.assign(content, length);
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return text;
}

void WriteClipboard(HWND owner, const std::wstring& text) {
    const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    const HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!data) return;
    if (void* to = GlobalLock(data)) {
        CopyMemory(to, text.c_str(), bytes);
        GlobalUnlock(data);
    }
    if (OpenClipboard(owner)) {
        EmptyClipboard();
        const bool given = SetClipboardData(CF_UNICODETEXT, data) != nullptr;  // Windows en devient propriétaire
        CloseClipboard();
        if (given) return;
    }
    GlobalFree(data);
}

std::wstring Widen(const std::string& utf8) {
    const int length = utf8.empty() ? 0 : MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring text(size_t(length), L'\0');
    if (length) MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), &text[0], length);
    return text;
}

}  // namespace sys
