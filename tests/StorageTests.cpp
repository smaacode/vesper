// Tests du dossier de données : reprise de celui d'une version précédente, écriture des réglages, journal,
// inventaire et suppression. Tout se passe dans un dossier temporaire, jamais dans les vrais réglages.
//   build.bat /test  ->  build\tests\stockage.exe
#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

#include "app/Identity.h"
#include "app/Storage.h"

namespace {

using storage::Content;

int g_checks = 0, g_failures = 0;

#define CHECK(condition)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(condition)) {                                                 \
            ++g_failures;                                                   \
            std::printf("ECHEC ligne %d : %s\n", __LINE__, #condition);     \
        }                                                                   \
    } while (0)

std::wstring g_root;  // prend la place de %LOCALAPPDATA%

std::wstring Current() { return g_root + L"\\" + identity::kId; }
std::wstring Former() { return g_root + L"\\" + identity::kFormerIds[0]; }

bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

int Count(Content content) {
    int count = 0;
    for (const storage::File& file : storage::Files()) count += file.content == content;
    return count;
}

// Premier lancement d'une nouvelle version : le dossier de l'ancienne est renommé, pas copié.
void Adoption() {
    CreateDirectoryW(Former().c_str(), nullptr);
    CHECK(storage::WriteText(Former() + L"\\reglages.ini", "version=2\r\nstrafe=2A\r\n"));
    CHECK(storage::ReadSettings() == "version=2\r\nstrafe=2A\r\n");
    CHECK(Exists(Current()));
    CHECK(!Exists(Former()));
}

void Settings() {
    CHECK(storage::WriteSettings("version=3\r\n"));
    CHECK(storage::ReadSettings() == "version=3\r\n");
    CHECK(Count(Content::Settings) == 1);
    CHECK(Count(Content::Temporary) == 0);  // le fichier d'écriture a pris la place de l'ancien

    // Un fichier démesuré n'est pas lu, et les réglages suivants le remplacent.
    CHECK(storage::WriteText(Current() + L"\\reglages.ini", std::string(64 * 1024 + 1, 'a')));
    CHECK(storage::ReadSettings().empty());
    CHECK(storage::WriteSettings("version=4\r\n"));
    CHECK(storage::ReadSettings() == "version=4\r\n");
}

// Pendant une suppression ou après un arrêt d'urgence, plus rien ne recrée un fichier.
void Freezing() {
    storage::Freeze(true);
    CHECK(!storage::WriteSettings("perdu"));
    storage::Log(L"perdu");
    CHECK(Count(Content::Journal) == 0);
    CHECK(storage::ReadSettings() == "version=4\r\n");
    storage::Freeze(false);

    storage::WriteFinalSettings("version=5\r\n");
    CHECK(storage::ReadSettings() == "version=5\r\n");
    CHECK(!storage::WriteSettings("perdu"));
    storage::WriteFinalSettings("");  // vide : rien n'est écrit
    CHECK(storage::ReadSettings() == "version=5\r\n");
    storage::Freeze(false);
}

void Journal() {
    storage::Log(L"Panne d'essai", 5);
    storage::Log(L"Seconde panne");
    const std::string log = storage::ReadText(Current() + L"\\cache\\journal.log");
    CHECK(Count(Content::Journal) == 1);
    CHECK(log.find("  Panne d'essai (code 5)\r\n") != std::string::npos);
    CHECK(log.find("  Seconde panne (code 0)\r\n") != std::string::npos);
}

void Purge() {
    const std::wstring stranger = Current() + L"\\cache\\autre.txt";
    CHECK(storage::WriteText(Current() + L"\\cache\\reglages-42.tmp", "interrompu"));
    CHECK(storage::WriteText(stranger, "ne vient pas de l'application"));
    CHECK(Count(Content::Temporary) == 1);
    CHECK(storage::Files().size() == 3);  // le fichier étranger n'est pas dans l'inventaire
    const std::vector<std::wstring> folders = storage::Folders();
    CHECK(folders.size() == 2 && folders[0] == Current() + L"\\cache" && folders[1] == Current());

    storage::PurgeCache();
    CHECK(Count(Content::Journal) == 0 && Count(Content::Temporary) == 0 && Count(Content::Settings) == 1);
    CHECK(Exists(stranger));
    DeleteFileW(stranger.c_str());
    storage::PurgeCache();
    CHECK(!Exists(Current() + L"\\cache"));
}

// Un ancien dossier revenu à côté du nouveau : la désinstallation doit le voir aussi.
void Leftover() {
    CreateDirectoryW(Former().c_str(), nullptr);
    CHECK(storage::WriteText(Former() + L"\\reglages.ini", "ancien"));
    CHECK(Count(Content::Settings) == 2);
    CHECK(storage::Folders().size() == 2);
    CHECK(storage::ReadSettings() == "version=5\r\n");  // le dossier actuel garde la priorité
    DeleteFileW((Former() + L"\\reglages.ini").c_str());
    RemoveDirectoryW(Former().c_str());
}

void Removal() {
    storage::DeleteSettings();
    CHECK(!Exists(Current()));
    CHECK(storage::ReadSettings().empty() && storage::Files().empty() && storage::Folders().empty());
}

}  // namespace

int main() {
    wchar_t temp[MAX_PATH], folder[MAX_PATH + 32];
    GetTempPathW(MAX_PATH, temp);
    wsprintfW(folder, L"%sstockage-test-%lu", temp, GetCurrentProcessId());
    CreateDirectoryW(folder, nullptr);
    SetEnvironmentVariableW(L"MACRO_TEST_DONNEES", folder);
    g_root = folder;

    Adoption();
    Settings();
    Freezing();
    Journal();
    Purge();
    Leftover();
    Removal();

    CHECK(RemoveDirectoryW(folder));  // il ne reste donc rien
    std::printf("%d verifications, %d echec(s)\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
