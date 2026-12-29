#include "app/Integrity.h"

#include <windows.h>
#include <bcrypt.h>
#include <softpub.h>
#include <wintrust.h>

#include <cstring>

#include "app/Identity.h"
#include "app/Storage.h"
#include "app/System.h"

namespace integrity {

namespace {

// Fichier lu en mémoire sans être copié.
class Mapped {
public:
    explicit Mapped(const std::wstring& path) {
        file_ = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
        LARGE_INTEGER size{};
        if (file_ == INVALID_HANDLE_VALUE || !GetFileSizeEx(file_, &size) || size.QuadPart <= 0 || size.HighPart)
            return;
        mapping_ = CreateFileMappingW(file_, nullptr, PAGE_READONLY, 0, 0, nullptr);
        bytes_ = mapping_ ? static_cast<const uint8_t*>(MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 0)) : nullptr;
        size_ = bytes_ ? size.LowPart : 0;
    }
    ~Mapped() {
        if (bytes_) UnmapViewOfFile(bytes_);
        if (mapping_) CloseHandle(mapping_);
        if (file_ != INVALID_HANDLE_VALUE) CloseHandle(file_);
    }
    Mapped(const Mapped&) = delete;
    Mapped& operator=(const Mapped&) = delete;

    const uint8_t* Bytes() const { return bytes_; }
    DWORD Size() const { return size_; }

private:
    HANDLE file_ = INVALID_HANDLE_VALUE, mapping_ = nullptr;
    const uint8_t* bytes_ = nullptr;
    DWORD size_ = 0;
};

std::string Hash(const uint8_t* bytes, DWORD size) {
    using Open = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE*, LPCWSTR, LPCWSTR, ULONG);
    using HashAll = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE, PUCHAR, ULONG, PUCHAR, ULONG, PUCHAR, ULONG);
    using Close = NTSTATUS(WINAPI*)(BCRYPT_ALG_HANDLE, ULONG);
    static const auto open = sys::Import<Open>(L"bcrypt.dll", "BCryptOpenAlgorithmProvider");
    static const auto hash = sys::Import<HashAll>(L"bcrypt.dll", "BCryptHash");
    static const auto close = sys::Import<Close>(L"bcrypt.dll", "BCryptCloseAlgorithmProvider");

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (!open || !hash || !close || open(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return {};
    uint8_t digest[32];
    const bool done = hash(algorithm, nullptr, 0, const_cast<PUCHAR>(bytes), size, digest, sizeof digest) >= 0;
    close(algorithm, 0);
    std::string text;
    for (uint8_t byte : digest)
        if (done) (text += "0123456789abcdef"[byte >> 4]) += "0123456789abcdef"[byte & 15];
    return text;
}

// Somme de contrôle du format PE : mots de 16 bits additionnés avec retenue, sans son propre champ.
bool ChecksumMatches(const uint8_t* bytes, DWORD size) {
    const auto word = [&](DWORD at) { return at + 1 < size ? DWORD(bytes[at] | bytes[at + 1] << 8) : 0; };
    if (size < 0x100 || word(0) != IMAGE_DOS_SIGNATURE) return false;
    const DWORD header = word(0x3C) | word(0x3E) << 16;
    const DWORD field = header + 4 + sizeof(IMAGE_FILE_HEADER) + offsetof(IMAGE_OPTIONAL_HEADER64, CheckSum);
    if (header > size - 0x100 || word(header) != (IMAGE_NT_SIGNATURE & 0xFFFF)) return false;
    DWORD sum = 0;
    for (DWORD at = 0; at < size; at += 2) {
        if (at == field || at == field + 2) continue;
        sum += at + 1 < size ? word(at) : bytes[at];
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    return sum + size == (word(field) | word(field + 2) << 16);
}

Signature CheckSignature(const std::wstring& path) {
    using Verify = LONG(WINAPI*)(HWND, GUID*, LPVOID);
    static const auto verify = sys::Import<Verify>(L"wintrust.dll", "WinVerifyTrust");
    if (!verify) return Signature::None;
    WINTRUST_FILE_INFO file{};
    file.cbStruct = sizeof file;
    file.pcwszFilePath = path.c_str();
    WINTRUST_DATA data{};
    data.cbStruct = sizeof data;
    data.dwUIChoice = WTD_UI_NONE;
    data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &file;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    data.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL | WTD_REVOCATION_CHECK_NONE;  // jamais de réseau
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const LONG result = verify(static_cast<HWND>(INVALID_HANDLE_VALUE), &policy, &data);
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    verify(static_cast<HWND>(INVALID_HANDLE_VALUE), &policy, &data);
    return result == ERROR_SUCCESS           ? Signature::Valid
           : result == TRUST_E_NOSIGNATURE ||
                   result == TRUST_E_SUBJECT_FORM_UNKNOWN || result == TRUST_E_PROVIDER_UNKNOWN
               ? Signature::None
               : Signature::Invalid;
}

// Empreinte publiée dans le fichier livré avec le programme : « empreinte  nom ».
std::string PublishedHash(const std::wstring& path) {
    const size_t slash = path.find_last_of(L'\\');
    const std::string sums = storage::ReadText(path.substr(0, slash + 1) + L"SHA256SUMS.txt");
    std::string line = "  ";
    for (const wchar_t* c = identity::kExecutable; *c; ++c) line += char(*c);  // nom en ASCII, voir identite.cmake
    line += '\n';
    const size_t name = (sums + '\n').find(line);
    return name != std::string::npos && name >= 64 ? sums.substr(name - 64, 64) : std::string();
}

}  // namespace

std::string Sha256(const std::wstring& path) {
    const Mapped file(path);
    return file.Size() ? Hash(file.Bytes(), file.Size()) : std::string();
}

Report Check(const std::wstring& path, std::string reference) {
    Report report;
    {
        const Mapped file(path);
        if (!file.Size()) return report;
        report.hash = Hash(file.Bytes(), file.Size());
        if (reference.empty()) reference = PublishedHash(path);
        report.program = !ChecksumMatches(file.Bytes(), file.Size()) ? Program::Damaged
                         : reference.empty() || report.hash.empty()  ? Program::Sound
                         : reference == report.hash                  ? Program::Verified
                                                                     : Program::Modified;
    }
    report.signature = CheckSignature(path);
    return report;
}

}  // namespace integrity
