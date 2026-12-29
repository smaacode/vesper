#include "app/Storage.h"

#include <windows.h>
#include <knownfolders.h>
#include <shlobj.h>

#include <atomic>

#include "app/Identity.h"

namespace {

constexpr DWORD kMaxTextSize = 64 * 1024;  // seize profiles en occupent moins de six mille
constexpr DWORD kMaxLogSize = 64 * 1024;

constexpr int kWriteAttempts = 3;  // un antivirus peut tenir le fichier un court instant

constexpr wchar_t kSettingsName[] = L"\\reglages.ini";
constexpr wchar_t kTemporaries[] = L"\\reglages-*.tmp";

std::atomic<bool> g_frozen{false};
std::atomic<int> g_writers{0};

struct Writing {
    Writing() { ++g_writers; }
    ~Writing() { --g_writers; }
};

// Un dossier remplacé par un lien pourrait mener ailleurs : on n'y touche pas.
bool IsPlainFolder(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) &&
           !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
}

bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

const std::wstring& LocalData() {
    static const std::wstring base = [] {
        std::wstring path;
#ifdef APP_ESSAI
        // Compilation d'essai uniquement : les essais n'écrivent jamais dans les vrais réglages.
        wchar_t test[MAX_PATH];
        const DWORD length = GetEnvironmentVariableW(L"MACRO_TEST_DONNEES", test, MAX_PATH);
        if (length && length < MAX_PATH) return std::wstring(test, length);
#endif
        PWSTR known = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &known))) path = known;
        CoTaskMemFree(known);
        return path;
    }();
    return base;
}

// Dossiers laissés par les versions précédentes, encore présents.
std::vector<std::wstring> FormerFolders() {
    std::vector<std::wstring> folders;
    if (LocalData().empty()) return folders;
    for (const wchar_t* const* id = identity::kFormerIds; *id; ++id) {
        const std::wstring folder = LocalData() + L"\\" + *id;
        if (IsPlainFolder(folder)) folders.push_back(folder);
    }
    return folders;
}

// Dossier des données. Au premier lancement d'une nouvelle version, l'ancien dossier est renommé
// d'un coup : réglages et profils sont repris tels quels. En cas de refus (fichier tenu par un autre
// programme), l'ancien dossier sert encore, et le renommage sera retenté au lancement suivant.
const std::wstring& AppFolder() {
    static const std::wstring folder = []() -> std::wstring {
        if (LocalData().empty()) return {};
        const std::wstring current = LocalData() + L"\\" + identity::kId;
        if (Exists(current)) return current;
        for (const std::wstring& former : FormerFolders()) {
            if (MoveFileExW(former.c_str(), current.c_str(), 0)) return current;
            return former;
        }
        return current;
    }();
    return folder;
}

std::wstring CacheFolder() { return AppFolder() + L"\\cache"; }
std::wstring SettingsPath() { return AppFolder() + kSettingsName; }
std::wstring LogPath() { return CacheFolder() + L"\\journal.log"; }

bool EnsureFolders() {
    if (AppFolder().empty()) return false;
    CreateDirectoryW(AppFolder().c_str(), nullptr);
    CreateDirectoryW(CacheFolder().c_str(), nullptr);
    const DWORD attributes = GetFileAttributesW(CacheFolder().c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool WriteWhole(const std::wstring& path, const std::string& content) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool complete = WriteFile(file, content.data(), DWORD(content.size()), &written, nullptr) &&
                          written == content.size() && FlushFileBuffers(file);
    CloseHandle(file);
    return complete;
}

// Écrit dans un fichier temporaire du cache, puis remplace l'ancien d'un coup.
bool ReplaceSettings(const std::string& content) {
    if (!EnsureFolders()) return false;

    wchar_t name[32];
    wsprintfW(name, L"\\reglages-%lu.tmp", GetCurrentThreadId());
    const std::wstring temp = CacheFolder() + name;

    const bool complete = WriteWhole(temp, content);
    for (int attempt = 0; complete && attempt < kWriteAttempts; ++attempt) {
        if (attempt) Sleep(15);
        if (MoveFileExW(temp.c_str(), SettingsPath().c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    }
    const DWORD error = GetLastError();
    DeleteFileW(temp.c_str());
    SetLastError(error);
    return false;
}

}  // namespace

namespace storage {

std::string ReadText(const std::wstring& path, bool* opened) {
    std::string content;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (opened) *opened = file != INVALID_HANDLE_VALUE;
    if (file == INVALID_HANDLE_VALUE) return content;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= kMaxTextSize) {
        content.resize(size_t(size.QuadPart));
        DWORD read = 0;
        if (!ReadFile(file, &content[0], DWORD(content.size()), &read, nullptr)) read = 0;
        content.resize(read);
    }
    CloseHandle(file);
    return content;
}

bool WriteText(const std::wstring& path, const std::string& content) { return WriteWhole(path, content); }

std::string ReadSettings() { return AppFolder().empty() ? std::string() : ReadText(SettingsPath()); }

bool WriteSettings(const std::string& content) {
    const Writing writing;
    return !g_frozen && ReplaceSettings(content);
}

void WriteFinalSettings(const std::string& content) {
    Freeze(true);
    if (!content.empty()) ReplaceSettings(content);
}

void Freeze(bool frozen) {
    g_frozen = frozen;
    for (int i = 0; frozen && g_writers && i < 50; ++i) Sleep(1);
}

void Log(const wchar_t* message, unsigned long error) {
    const Writing writing;
    if (g_frozen || !EnsureFolders()) return;
    HANDLE file = CreateFileW(LogPath().c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                              OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    if (GetFileSize(file, nullptr) < kMaxLogSize) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        wchar_t line[512];
        wsprintfW(line, L"%04u-%02u-%02u %02u:%02u:%02u  %.380s (code %lu)\r\n", now.wYear, now.wMonth, now.wDay,
                  now.wHour, now.wMinute, now.wSecond, message, error);
        char utf8[1200];
        const int length = WideCharToMultiByte(CP_UTF8, 0, line, -1, utf8, sizeof utf8, nullptr, nullptr);
        DWORD written = 0;
        if (length > 1) WriteFile(file, utf8, DWORD(length - 1), &written, nullptr);
    }
    CloseHandle(file);
}

std::vector<File> Files() {
    std::vector<File> files;
    if (AppFolder().empty()) return files;
    const auto add = [&files](Content content, const std::wstring& path) {
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) &&
            !(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            files.push_back({content, path, uint64_t(data.nFileSizeHigh) << 32 | data.nFileSizeLow});
    };
    // Le dossier actuel, puis celui d'une version précédente s'il existe encore à côté.
    std::vector<std::wstring> folders = {AppFolder()};
    for (const std::wstring& former : FormerFolders())
        if (CompareStringOrdinal(former.c_str(), -1, AppFolder().c_str(), -1, TRUE) != CSTR_EQUAL)
            folders.push_back(former);
    for (const std::wstring& folder : folders) {
        add(Content::Settings, folder + kSettingsName);
        const std::wstring cache = folder + L"\\cache";
        if (!IsPlainFolder(cache)) continue;
        add(Content::Journal, cache + L"\\journal.log");
        WIN32_FIND_DATAW found;
        HANDLE search = FindFirstFileW((cache + kTemporaries).c_str(), &found);
        if (search == INVALID_HANDLE_VALUE) continue;
        do add(Content::Temporary, cache + L"\\" + found.cFileName);
        while (FindNextFileW(search, &found));
        FindClose(search);
    }
    return files;
}

std::vector<std::wstring> Folders() {
    std::vector<std::wstring> folders;
    if (AppFolder().empty()) return folders;
    std::vector<std::wstring> roots = {AppFolder()};
    for (const std::wstring& former : FormerFolders())
        if (CompareStringOrdinal(former.c_str(), -1, AppFolder().c_str(), -1, TRUE) != CSTR_EQUAL)
            roots.push_back(former);
    for (const std::wstring& root : roots)
        for (const std::wstring& folder : {root + L"\\cache", root})
            if (IsPlainFolder(folder)) folders.push_back(folder);
    return folders;
}

void PurgeCache() {
    for (const File& file : Files())
        if (file.content != Content::Settings) DeleteFileW(file.path.c_str());
    if (!AppFolder().empty() && IsPlainFolder(CacheFolder()))
        RemoveDirectoryW(CacheFolder().c_str());  // sans effet s'il reste un fichier étranger
}

void DeleteSettings() {
    if (AppFolder().empty()) return;
    DeleteFileW(SettingsPath().c_str());
    RemoveDirectoryW(AppFolder().c_str());  // seulement s'il est vide
}

}  // namespace storage
