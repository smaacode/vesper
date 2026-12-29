#include "app/Setup.h"

#include <knownfolders.h>
#include <objbase.h>
#include <shlobj.h>

#include "app/Com.h"
#include "app/Compat.h"
#include "app/Identity.h"
#include "app/Integrity.h"
#include "app/Storage.h"
#include "app/System.h"
#include "ui/Strings.h"
#include "version.h"

namespace setup {

namespace {

constexpr wchar_t kUninstallRoot[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\";
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
// Windows y note si l'utilisateur a coupé ce démarrage dans ses paramètres.
constexpr wchar_t kApprovedKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
constexpr wchar_t kRegistry[] = L"HKCU\\";

constexpr int kEraseAttempts = 40;  // dix secondes : un antivirus peut encore lire le fichier

#define WIDEN_(text) L##text
#define WIDEN(text) WIDEN_(text)
constexpr wchar_t kVersion[] = WIDEN(APP_VERSION_TEXT);

std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR path = nullptr;
    std::wstring folder;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, nullptr, &path))) folder = path;
    CoTaskMemFree(path);
    return folder;
}

// Emplacement prévu par Windows pour les programmes installés par un seul utilisateur.
std::wstring ProgramsFolder() {
    std::wstring programs = KnownFolder(FOLDERID_UserProgramFiles);
    if (programs.empty()) {
        programs = KnownFolder(FOLDERID_LocalAppData);
        if (programs.empty()) return programs;
        programs += L"\\Programs";
    }
    return programs;
}
std::wstring InstallFolder() {
    const std::wstring programs = ProgramsFolder();
    return programs.empty() ? programs : programs + L"\\" + identity::kId;
}
std::wstring InstallPath() {
    const std::wstring folder = InstallFolder();
    return folder.empty() ? folder : folder + L"\\" + identity::kExecutable;
}
std::wstring UninstallKey() { return std::wstring(kUninstallRoot) + identity::kId; }
std::wstring HelperPrefix() { return std::wstring(identity::kId) + L"-retrait-"; }

// Noms que l'exécutable installé peut porter : l'actuel en premier, puis ceux des versions précédentes
// installées sous le même identifiant (config/identite.cmake).
std::vector<std::wstring> InstallPaths() {
    std::vector<std::wstring> paths;
    const std::wstring folder = InstallFolder();
    if (folder.empty()) return paths;
    paths.push_back(folder + L"\\" + identity::kExecutable);
    for (const wchar_t* const* name = identity::kFormerExecutables; *name; ++name)
        paths.push_back(folder + L"\\" + *name);
    return paths;
}

// Raccourci nommé d'après le nom affiché, dans la langue de l'installation.
std::wstring ShortcutPathFor(const wchar_t* name) {
    const std::wstring programs = KnownFolder(FOLDERID_Programs);
    return programs.empty() ? programs : programs + L"\\" + name + L".lnk";
}
std::wstring NewShortcutPath() { return ShortcutPathFor(text::kAppTitle.Get()); }

std::wstring TempFolder() {
    wchar_t path[MAX_PATH + 1];
    const DWORD length = GetTempPathW(ARRAYSIZE(path), path);
    return length && length < ARRAYSIZE(path) ? std::wstring(path, length) : std::wstring();
}

bool Exists(const std::wstring& path, uint64_t* bytes = nullptr) {
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (path.empty() || !GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) return false;
    if (bytes) *bytes = uint64_t(data.nFileSizeHigh) << 32 | data.nFileSizeLow;
    return true;
}

bool SamePath(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
}

// `folder` est le dossier de `path`, ou un de ses parents.
bool Holds(const std::wstring& folder, const std::wstring& path) {
    return !folder.empty() && path.size() > folder.size() && path[folder.size()] == L'\\' &&
           SamePath(path.substr(0, folder.size()), folder);
}

std::wstring Parent(const std::wstring& path) {
    const size_t slash = path.find_last_of(L'\\');
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

std::wstring Quoted(const std::wstring& path) { return L"\"" + path + L"\""; }

// Exécutables installés par une version précédente sous un autre nom de fichier, et encore présents.
std::vector<std::wstring> RenamedPrograms() {
    std::vector<std::wstring> found;
    const std::vector<std::wstring> paths = InstallPaths();
    for (size_t i = 1; i < paths.size(); ++i)
        if (Exists(paths[i])) found.push_back(paths[i]);
    return found;
}

// Copie installée : sous le nom actuel, sinon sous celui d'une version précédente, pas encore remplacée.
std::wstring InstalledProgram() {
    for (const std::wstring& path : InstallPaths())
        if (Exists(path)) return path;
    return {};
}

// ---------------------------------------------------------------- registre (HKEY_CURRENT_USER)

std::wstring ReadString(const wchar_t* key, const wchar_t* name) {
    wchar_t text[1024];
    DWORD size = sizeof text;
    return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS
               ? std::wstring(text)
               : std::wstring();
}
bool WriteString(HKEY key, const wchar_t* name, const std::wstring& value) {
    return RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()),
                          DWORD((value.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}
bool WriteNumber(HKEY key, const wchar_t* name, DWORD value) {
    return RegSetValueExW(key, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof value) ==
           ERROR_SUCCESS;
}
bool HasValue(const wchar_t* key, const wchar_t* name) {
    return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_ANY, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
}
bool HasKey(const wchar_t* key) {
    HKEY opened = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_READ, &opened) != ERROR_SUCCESS) return false;
    RegCloseKey(opened);
    return true;
}

// ---------------------------------------------------------------- raccourci

bool CreateShortcut(const std::wstring& path, const std::wstring& target, const std::wstring& folder) {
    Com<IShellLinkW> link;
    Com<IPersistFile> file;
    return sys::StartCom() &&
           SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IShellLinkW),
                                      reinterpret_cast<void**>(link.Out()))) &&
           SUCCEEDED(link->SetPath(target.c_str())) && SUCCEEDED(link->SetWorkingDirectory(folder.c_str())) &&
           SUCCEEDED(link->SetIconLocation(target.c_str(), 0)) && link.As(file) &&
           SUCCEEDED(file->Save(path.c_str(), TRUE));
}

std::wstring ShortcutTarget(const std::wstring& path) {
    Com<IShellLinkW> link;
    Com<IPersistFile> file;
    wchar_t target[MAX_PATH] = L"";
    if (!Exists(path) || !sys::StartCom() ||
        FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IShellLinkW),
                                reinterpret_cast<void**>(link.Out()))) ||
        !link.As(file) || FAILED(file->Load(path.c_str(), STGM_READ)))
        return {};
    link->GetPath(target, ARRAYSIZE(target), nullptr, SLGP_RAWPATH);
    return target;
}

// Raccourcis de la copie installée : celui noté à l'installation, et ceux qui portent l'un des noms
// possibles, d'aujourd'hui ou d'avant le nom officiel. Un raccourci du même nom qui mène ailleurs qu'à
// l'exécutable installé n'est pas le nôtre. Il n'y en a qu'un, sauf après une mise à jour interrompue.
std::vector<std::wstring> InstalledShortcuts() {
    std::vector<std::wstring> found;
    const std::vector<std::wstring> programs = InstallPaths();
    const std::wstring noted = ReadString(UninstallKey().c_str(), L"Raccourci");
    for (const std::wstring& path :
         {noted, ShortcutPathFor(identity::kNameFrench), ShortcutPathFor(identity::kNameEnglish),
          ShortcutPathFor(identity::kGenericFrench), ShortcutPathFor(identity::kGenericEnglish)}) {
        if (path.empty() || !Exists(path)) continue;
        bool known = false;
        for (const std::wstring& listed : found) known = known || SamePath(listed, path);
        if (known) continue;
        const std::wstring target = ShortcutTarget(path);
        for (const std::wstring& program : programs) {
            if (!SamePath(target, program)) continue;
            found.push_back(path);
            break;
        }
    }
    return found;
}

bool HoldsSettings(const std::wstring& folder) {
    for (const storage::File& file : storage::Files())
        if (file.content == storage::Content::Settings && Holds(folder, file.path)) return true;
    return false;
}

// ---------------------------------------------------------------- versions précédentes

// Installation laissée par une version précédente, sous son ancien identifiant.
struct Former {
    const wchar_t* id;
    std::wstring key;      // sans « HKCU\ »
    std::wstring program;  // exécutable installé
    std::wstring folder;
    std::wstring shortcut;
};

std::vector<Former> FormerInstalls() {
    std::vector<Former> found;
    const std::wstring programs = ProgramsFolder();
    for (const wchar_t* const* id = identity::kFormerIds; *id; ++id) {
        Former former{*id, std::wstring(kUninstallRoot) + *id, {}, {}, {}};
        if (!HasKey(former.key.c_str())) continue;
        // « chemin,0 », écrit par l'installation de cette version.
        std::wstring icon = ReadString(former.key.c_str(), L"DisplayIcon");
        const size_t comma = icon.find_last_of(L',');
        if (comma != std::wstring::npos) icon.resize(comma);
        if (icon.size() > 1 && icon.front() == L'"') icon = icon.substr(1, icon.size() - 2);
        const std::wstring expected = programs + L"\\" + *id;
        // Seul un exécutable rangé dans le dossier prévu est considéré comme le sien.
        former.program = !programs.empty() && Holds(expected, icon) ? icon : std::wstring();
        former.folder = programs.empty() ? std::wstring() : expected;
        const std::wstring shortcut = ShortcutPathFor(*id);
        if (!former.program.empty() && Exists(shortcut) && SamePath(ShortcutTarget(shortcut), former.program))
            former.shortcut = shortcut;
        found.push_back(former);
    }
    return found;
}

// ---------------------------------------------------------------- restes

// Copies d'installation interrompues, anciennes versions et assistants de retrait, reconnus à leur nom exact.
void AddLeftovers(std::vector<Item>& items) {
    uint64_t bytes = 0;
    std::vector<std::wstring> programs = InstallPaths();
    for (const Former& former : FormerInstalls()) programs.push_back(former.program);
    for (const std::wstring& installed : programs)
        for (const wchar_t* suffix : {L".nouveau", L".ancien"})
            if (!installed.empty() && Exists(installed + suffix, &bytes))
                items.push_back({Kind::Temporary, installed + suffix, bytes});

    const std::wstring temp = TempFolder();
    if (temp.empty()) return;
    for (const std::wstring& prefix : {HelperPrefix(), std::wstring(compat::kFormerHelperPrefix)}) {
        WIN32_FIND_DATAW found;
        HANDLE search = FindFirstFileW((temp + prefix + L"*.exe").c_str(), &found);
        if (search == INVALID_HANDLE_VALUE) continue;
        do
            items.push_back(
                {Kind::Temporary, temp + found.cFileName, uint64_t(found.nFileSizeHigh) << 32 | found.nFileSizeLow});
        while (FindNextFileW(search, &found));
        FindClose(search);
    }
}

bool Lists(const std::vector<Item>& items, const std::wstring& path) {
    for (const Item& item : items)
        if (SamePath(item.path, path)) return true;
    return false;
}

// Vrai si le dossier contient autre chose que ce que l'application y a mis.
bool HoldsOthers(const std::wstring& folder, const std::vector<Item>& ours) {
    WIN32_FIND_DATAW found;
    const HANDLE search = FindFirstFileW((folder + L"\\*").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) return false;
    bool others = false;
    do {
        const std::wstring name = found.cFileName;
        others = others || (name != L"." && name != L".." && !Lists(ours, folder + L"\\" + name));
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return others;
}

// Dossier d'installation, actuel ou d'une version précédente.
bool IsInstallFolder(const std::wstring& path) {
    if (SamePath(path, InstallFolder())) return true;
    for (const Former& former : FormerInstalls())
        if (SamePath(path, former.folder)) return true;
    const std::wstring programs = ProgramsFolder();
    for (const wchar_t* const* id = identity::kFormerIds; *id; ++id)
        if (!programs.empty() && SamePath(path, programs + L"\\" + *id)) return true;
    return false;
}

void Delete(const Item& item) {
    switch (item.kind) {
        case Kind::AppEntry:
            // Uniquement les clés que l'inventaire a lui-même trouvées : « HKCU\...\Uninstall\<identifiant> ».
            if (item.path.compare(0, 5, kRegistry) == 0)
                RegDeleteTreeW(HKEY_CURRENT_USER, item.path.substr(5).c_str());
            break;
        case Kind::Startup: {
            const std::wstring name = item.path.substr(item.path.find_last_of(L'\\') + 1);
            for (const wchar_t* key : {kRunKey, kApprovedKey}) RegDeleteKeyValueW(HKEY_CURRENT_USER, key, name.c_str());
            break;
        }
        case Kind::Folder: RemoveDirectoryW(item.path.c_str()); break;
        default:
            if (!SamePath(item.path, ProgramPath())) DeleteFileW(item.path.c_str());
    }
}

// Valeur de démarrage d'une version précédente, encore présente.
std::vector<const wchar_t*> FormerStartups() {
    std::vector<const wchar_t*> names;
    for (const wchar_t* const* id = identity::kFormerIds; *id; ++id)
        if (HasValue(kRunKey, *id) || HasValue(kApprovedKey, *id)) names.push_back(*id);
    return names;
}

// Reprend le lancement avec Windows d'une version précédente sous le nouvel identifiant, sans perdre
// le choix fait dans les paramètres de Windows (démarrage coupé).
void AdoptFormerStartup() {
    for (const wchar_t* former : FormerStartups()) {
        const bool on = HasValue(kRunKey, former);
        BYTE state[16] = {};
        DWORD size = sizeof state;
        const bool known = RegGetValueW(HKEY_CURRENT_USER, kApprovedKey, former, RRF_RT_REG_BINARY, nullptr, state,
                                        &size) == ERROR_SUCCESS;
        if (known && !HasValue(kApprovedKey, identity::kId)) {
            HKEY key = nullptr;
            if (RegCreateKeyExW(HKEY_CURRENT_USER, kApprovedKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) ==
                ERROR_SUCCESS) {
                RegSetValueExW(key, identity::kId, 0, REG_BINARY, state, size);
                RegCloseKey(key);
            }
        }
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, former);
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kApprovedKey, former);
        if (on) SetStartsWithWindows(true);
    }
}

// Après une mise à jour : retire l'installation d'une version précédente, désormais remplacée.
void RemoveFormerInstalls() {
    for (const Former& former : FormerInstalls()) {
        if (!former.shortcut.empty()) DeleteFileW(former.shortcut.c_str());
        if (!former.program.empty() && !SamePath(former.program, ProgramPath())) {
            DeleteFileW(former.program.c_str());
            for (const wchar_t* suffix : {L".nouveau", L".ancien"}) DeleteFileW((former.program + suffix).c_str());
        }
        if (former.program.empty() || !Exists(former.program)) RegDeleteTreeW(HKEY_CURRENT_USER, former.key.c_str());
        if (!former.folder.empty()) RemoveDirectoryW(former.folder.c_str());  // seulement s'il est vide
    }
}

// Après une mise à jour : retire l'exécutable qu'une version précédente a installé sous un autre nom de
// fichier, et ce qu'elle a pu laisser à côté. Jamais le programme en cours.
void RemoveRenamedPrograms() {
    const std::vector<std::wstring> paths = InstallPaths();
    for (size_t i = 1; i < paths.size(); ++i) {
        if (SamePath(paths[i], ProgramPath())) continue;
        for (const wchar_t* suffix : {L"", L".nouveau", L".ancien"}) DeleteFileW((paths[i] + suffix).c_str());
    }
}

}  // namespace

// ---------------------------------------------------------------- inventaire

std::wstring ProgramPath() {
    static const std::wstring path = [] {
        std::wstring name(MAX_PATH, L'\0');
        for (;;) {
            const DWORD length = GetModuleFileNameW(nullptr, &name[0], DWORD(name.size()));
            if (length < name.size()) {
                name.resize(length);
                return name;
            }
            name.resize(name.size() * 2);
        }
    }();
    return path;
}

std::vector<Item> Inventory() {
    std::vector<Item> items;
    uint64_t bytes = 0;

    // La copie installée, sous son nom actuel ou sous celui d'une version précédente pas encore mise à
    // jour ; sans elle, ce programme. Lancée d'ailleurs, une autre copie n'est jamais touchée.
    const std::wstring installed = InstalledProgram();
    const std::wstring program = installed.empty() ? ProgramPath() : installed;
    if (Exists(program, &bytes)) items.push_back({Kind::Program, program, bytes});
    // Après une mise à jour interrompue, l'ancien fichier peut rester à côté du nouveau.
    for (const std::wstring& renamed : RenamedPrograms())
        if (!Lists(items, renamed) && Exists(renamed, &bytes)) items.push_back({Kind::Program, renamed, bytes});

    for (const std::wstring& shortcut : InstalledShortcuts())
        if (Exists(shortcut, &bytes)) items.push_back({Kind::Shortcut, shortcut, bytes});
    if (HasKey(UninstallKey().c_str())) items.push_back({Kind::AppEntry, kRegistry + UninstallKey()});
    if (HasValue(kRunKey, identity::kId) || HasValue(kApprovedKey, identity::kId))
        items.push_back({Kind::Startup, std::wstring(kRegistry) + kRunKey + L"\\" + identity::kId});

    // Ce qu'une version précédente a installé sous son ancien identifiant.
    for (const Former& former : FormerInstalls()) {
        if (!former.program.empty() && !Lists(items, former.program) && Exists(former.program, &bytes))
            items.push_back({Kind::Program, former.program, bytes});
        if (!former.shortcut.empty() && Exists(former.shortcut, &bytes))
            items.push_back({Kind::Shortcut, former.shortcut, bytes});
        items.push_back({Kind::AppEntry, kRegistry + former.key});
    }
    for (const wchar_t* former : FormerStartups())
        items.push_back({Kind::Startup, std::wstring(kRegistry) + kRunKey + L"\\" + former});

    for (const storage::File& file : storage::Files()) {
        const Kind kind = file.content == storage::Content::Settings  ? Kind::Settings
                          : file.content == storage::Content::Journal ? Kind::Journal
                                                                      : Kind::Temporary;
        items.push_back({kind, file.path, file.bytes});
    }
    AddLeftovers(items);
    for (const std::wstring& folder : storage::Folders()) items.push_back({Kind::Folder, folder});
    if (Exists(InstallFolder())) items.push_back({Kind::Folder, InstallFolder()});
    for (const Former& former : FormerInstalls())
        if (!former.folder.empty() && Exists(former.folder) && !Lists(items, former.folder))
            items.push_back({Kind::Folder, former.folder});
    return items;
}

bool Removes(Scope scope, const Item& item) {
    switch (item.kind) {
        case Kind::Program:
        case Kind::Shortcut:
        case Kind::AppEntry: return scope != Scope::Reset;
        case Kind::Settings: return scope != Scope::Standard;
        case Kind::Folder:
            if (IsInstallFolder(item.path)) return scope != Scope::Reset;
            return scope != Scope::Standard || !HoldsSettings(item.path);  // les réglages gardés restent à leur place
        default: return true;
    }
}

std::vector<Outcome> Remove(Scope scope) {
    const std::vector<Item> before = Inventory();
    for (const Item& item : before)
        if (Removes(scope, item)) Delete(item);
    const std::vector<Item> after = Inventory();

    std::vector<Outcome> outcomes;
    for (const Item& item : before) {
        Fate fate = Fate::Stuck;
        if (!Lists(after, item.path)) fate = Fate::Gone;
        else if (!Removes(scope, item)) fate = Fate::Kept;
        else if (SamePath(item.path, ProgramPath()) || Holds(item.path, ProgramPath())) fate = Fate::AtExit;
        else if (item.kind == Kind::Folder && HoldsOthers(item.path, after)) fate = Fate::Shared;
        outcomes.push_back({item, fate});
    }
    return outcomes;
}

// ---------------------------------------------------------------- retrait du programme

namespace {

void SayProgramStays(const std::wstring& path) {
    MessageBoxW(nullptr, (text::kProgramStays.Get() + (L"\n\n" + path)).c_str(), text::kAppTitle.Get(),
                MB_OK | MB_ICONWARNING);
}

bool StartHelper(bool silent) {
    const std::wstring temp = TempFolder();
    if (temp.empty()) return false;
    wchar_t number[24];
    wsprintfW(number, L"%lu.exe", GetCurrentProcessId());
    const std::wstring copy = temp + HelperPrefix() + number;
    if (!CopyFileW(ProgramPath().c_str(), copy.c_str(), FALSE)) return false;

    // La copie est ouverte avec DELETE_ON_CLOSE : Windows l'efface quand plus personne ne la tient.
    SECURITY_ATTRIBUTES inherit = {sizeof inherit, nullptr, TRUE};
    const HANDLE file = CreateFileW(copy.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, &inherit,
                                    OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    HANDLE self = nullptr;
    DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &self, SYNCHRONIZE, TRUE, 0);
    if (file == INVALID_HANDLE_VALUE || !self) {
        if (self) CloseHandle(self);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
        else DeleteFileW(copy.c_str());
        return false;
    }
    wchar_t handle[24];
    wsprintfW(handle, L"%lu", ULONG(reinterpret_cast<UINT_PTR>(self)));
    std::wstring command = Quoted(copy) + L" /retirer " + handle + L" " + Quoted(ProgramPath()) +
                           (text::Current() == text::Language::English ? L" /en" : L" /fr") +
                           (silent ? L" /silencieux" : L"");
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION process{};
    const bool started = CreateProcessW(copy.c_str(), &command[0], nullptr, nullptr, TRUE, 0, nullptr, temp.c_str(),
                                        &start, &process);
    if (started) {  // les deux handles sont déjà transmis
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    CloseHandle(self);
    CloseHandle(file);
    return started;
}

}  // namespace

bool EraseOnExit(bool silent) {
    const bool started = StartHelper(silent);
    if (!started && !silent) SayProgramStays(ProgramPath());
    return started;
}

int EraseProgram(const std::wstring& handle, const std::wstring& path, bool silent) {
    ULONG_PTR value = 0;
    for (wchar_t c : handle) value = value * 10 + ULONG_PTR(c - L'0');
    WaitForSingleObject(reinterpret_cast<HANDLE>(value), 30000);

    // N'efface que sa propre copie conforme : cette commande ne peut pas servir à supprimer autre chose.
    const std::string own = integrity::Sha256(ProgramPath());
    bool gone = !Exists(path);
    for (int attempt = 0; attempt < kEraseAttempts && !gone; ++attempt) {
        if (attempt) Sleep(250);
        const std::string hash = integrity::Sha256(path);
        if (!hash.empty() && hash != own) break;
        gone = (!own.empty() && hash == own && DeleteFileW(path.c_str())) || !Exists(path);
    }
    if (IsInstallFolder(Parent(path))) RemoveDirectoryW(Parent(path).c_str());  // s'il est vide
    if (!gone && !silent) SayProgramStays(path);

    // Windows ne peut effacer cette copie qu'une fois son exécution terminée. Un programme du système
    // garde donc son handle un instant de plus, sans rien faire d'autre.
    wchar_t system[MAX_PATH];
    if (GetSystemDirectoryW(system, ARRAYSIZE(system))) {
        const std::wstring shell = std::wstring(system) + L"\\cmd.exe";
        std::wstring command = Quoted(shell) + L" /d /c exit";
        STARTUPINFOW start{};
        start.cb = sizeof start;
        PROCESS_INFORMATION process{};
        if (CreateProcessW(shell.c_str(), &command[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, system,
                           &start, &process)) {
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
        }
    }
    return gone ? 0 : 1;
}

// ---------------------------------------------------------------- installation

Installed Find() {
    Installed found;
    const std::wstring key = UninstallKey();
    // Sous le nom de fichier actuel, ou sous celui d'une version précédente : « Mettre à jour » la remplacera.
    const std::wstring installed = InstalledProgram();
    if (HasKey(key.c_str()) && !installed.empty()) {
        found.path = installed;
        found.version = ReadString(key.c_str(), L"DisplayVersion");
        for (wchar_t c : ReadString(key.c_str(), L"Sha256")) found.hash += char(c);
        return found;
    }
    // Version précédente installée sous son ancien identifiant : « Mettre à jour » la remplacera.
    for (const Former& former : FormerInstalls()) {
        if (former.program.empty() || !Exists(former.program)) continue;
        found.path = former.program;
        found.version = ReadString(former.key.c_str(), L"DisplayVersion");
        for (wchar_t c : ReadString(former.key.c_str(), L"Sha256")) found.hash += char(c);
        return found;
    }
    return found;
}

bool RunningInstalled() { return SamePath(ProgramPath(), InstallPath()); }

std::vector<Item> InstallPlan() {
    return {{Kind::Program, InstallPath()},
            {Kind::Shortcut, NewShortcutPath()},
            {Kind::AppEntry, kRegistry + UninstallKey()}};
}

bool InstallReplaces(const Item& item) {
    return item.kind == Kind::AppEntry ? HasKey(UninstallKey().c_str()) : Exists(item.path);
}

std::vector<Item> InstallRemoves() {
    std::vector<Item> items;
    uint64_t bytes = 0;
    for (const std::wstring& renamed : RenamedPrograms())
        if (!SamePath(renamed, ProgramPath()) && Exists(renamed, &bytes))
            items.push_back({Kind::Program, renamed, bytes});
    for (const std::wstring& shortcut : InstalledShortcuts())
        if (!SamePath(shortcut, NewShortcutPath()) && Exists(shortcut, &bytes))
            items.push_back({Kind::Shortcut, shortcut, bytes});
    return items;
}

bool Install() {
    const std::wstring folder = InstallFolder(), path = InstallPath(), fresh = path + L".nouveau";
    const std::wstring key = UninstallKey(), shortcut = NewShortcutPath();
    if (folder.empty() || RunningInstalled()) return false;
    // Une version précédente installée sous un autre nom de fichier est aussi une mise à jour : son
    // exécutable et son raccourci ne partent qu'une fois la nouvelle copie en place et inscrite.
    const bool update = !InstalledProgram().empty();
    const std::vector<Item> replaced = InstallRemoves();
    const std::string hash = integrity::Sha256(ProgramPath());
    SHCreateDirectoryExW(nullptr, folder.c_str(), nullptr);

    // La copie est vérifiée avant de prendre la place de l'ancienne. CopyFile garde la marque « venu
    // d'Internet » : les contrôles de Windows s'appliquent aussi au programme installé.
    uint64_t bytes = 0;
    bool done = !hash.empty() && CopyFileW(ProgramPath().c_str(), fresh.c_str(), FALSE) &&
                integrity::Sha256(fresh) == hash &&
                MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) && Exists(path, &bytes);
    done = done && CreateShortcut(shortcut, path, folder);

    HKEY opened = nullptr;
    done = done && RegCreateKeyExW(HKEY_CURRENT_USER, key.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &opened,
                                   nullptr) == ERROR_SUCCESS;
    if (done) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        wchar_t date[16];
        wsprintfW(date, L"%04u%02u%02u", now.wYear, now.wMonth, now.wDay);
        done = WriteString(opened, L"DisplayName", text::kAppTitle.Get()) &&
               WriteString(opened, L"DisplayVersion", kVersion) &&
               WriteString(opened, L"Publisher", identity::kPublisher) &&
               WriteString(opened, L"DisplayIcon", path + L",0") && WriteString(opened, L"InstallLocation", folder) &&
               WriteString(opened, L"InstallDate", date) &&
               WriteString(opened, L"UninstallString", Quoted(path) + L" /desinstaller") &&
               WriteString(opened, L"QuietUninstallString", Quoted(path) + L" /desinstaller /silencieux") &&
               WriteString(opened, L"Sha256", std::wstring(hash.begin(), hash.end())) &&
               WriteString(opened, L"Raccourci", shortcut) &&
               WriteNumber(opened, L"EstimatedSize", DWORD((bytes + 1023) / 1024)) &&
               WriteNumber(opened, L"NoModify", 1) && WriteNumber(opened, L"NoRepair", 1);
    }
    if (opened) RegCloseKey(opened);
    if (done) {
        // Un raccourci laissé sous un autre nom par une installation précédente est remplacé, comme
        // l'exécutable qu'elle avait installé sous un autre nom de fichier.
        for (const Item& item : replaced)
            if (item.kind == Kind::Shortcut) DeleteFileW(item.path.c_str());
        RemoveRenamedPrograms();
        AdoptFormerStartup();
        if (StartsWithWindows() != Startup::Off) SetStartsWithWindows(true);  // pointe vers la copie installée
        RemoveFormerInstalls();
        return true;
    }

    const DWORD error = GetLastError();
    storage::Log(L"Installation interrompue", error);
    DeleteFileW(fresh.c_str());
    if (!update) {
        RegDeleteTreeW(HKEY_CURRENT_USER, key.c_str());
        if (SamePath(ShortcutTarget(shortcut), path)) DeleteFileW(shortcut.c_str());
        DeleteFileW(path.c_str());
        RemoveDirectoryW(folder.c_str());
    }
    return false;
}

bool StartInstalled() {
    wchar_t wait[32];
    wsprintfW(wait, L" /apres %lu", GetCurrentProcessId());
    const std::wstring path = InstallPath();
    std::wstring command = Quoted(path) + wait;
    STARTUPINFOW start{};
    start.cb = sizeof start;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(path.c_str(), &command[0], nullptr, nullptr, FALSE, 0, nullptr, InstallFolder().c_str(), &start,
                        &process))
        return false;
    AllowSetForegroundWindow(process.dwProcessId);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

// ---------------------------------------------------------------- démarrage avec Windows

Startup StartsWithWindows() {
    const wchar_t* name = identity::kId;
    if (!HasValue(kRunKey, name)) {
        const std::vector<const wchar_t*> formers = FormerStartups();
        if (formers.empty() || !HasValue(kRunKey, formers.front())) return Startup::Off;
        name = formers.front();  // inscription d'une version précédente, pas encore reprise
    }
    BYTE state[16] = {};
    DWORD size = sizeof state;
    const bool known =
        RegGetValueW(HKEY_CURRENT_USER, kApprovedKey, name, RRF_RT_REG_BINARY, nullptr, state, &size) == ERROR_SUCCESS;
    return known && size && (state[0] & 1) ? Startup::Blocked : Startup::On;  // premier octet impair : coupé
}

bool SetStartsWithWindows(bool on) {
    if (!on) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, identity::kId);
        for (const wchar_t* former : FormerStartups()) {
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, former);
            RegDeleteKeyValueW(HKEY_CURRENT_USER, kApprovedKey, former);
        }
        return !HasValue(kRunKey, identity::kId);
    }
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) !=
        ERROR_SUCCESS)
        return false;
    const std::wstring path =
        Exists(InstallPath()) && HasKey(UninstallKey().c_str()) ? InstallPath() : ProgramPath();
    const bool written = WriteString(key, identity::kId, Quoted(path) + L" /demarrage");
    RegCloseKey(key);
    return written;
}

void RepairStartup() {
    AdoptFormerStartup();
    const std::wstring command = ReadString(kRunKey, identity::kId);
    const size_t end = command.find(L'"', 1);
    if (command.empty() || command[0] != L'"' || end == std::wstring::npos) return;
    if (!Exists(command.substr(1, end - 1))) SetStartsWithWindows(true);
}

}  // namespace setup
