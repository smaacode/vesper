// Données de l'application, réunies dans un seul dossier, nommé d'après l'identifiant technique de
// config/identite.cmake. Rien n'est lu ni écrit ailleurs, sauf le fichier que l'utilisateur choisit
// lui-même pour importer ou exporter :
//   %LOCALAPPDATA%\<identifiant>\reglages.ini            réglages et profils
//   %LOCALAPPDATA%\<identifiant>\cache\journal.log       erreurs, jamais une touche ni une saisie
//   %LOCALAPPDATA%\<identifiant>\cache\*.tmp             écriture en cours
// Le dossier d'une version précédente (ancien identifiant) est renommé au premier lancement : les
// réglages sont repris tels quels. Si Windows refuse, l'ancien dossier reste utilisé.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace storage {

// Contenu du fichier de réglages, vide s'il n'existe pas.
std::string ReadSettings();

// Écrit dans un fichier temporaire puis remplace l'ancien d'un coup :
// une coupure en pleine écriture ne peut pas abîmer les réglages.
bool WriteSettings(const std::string& content);

// Arrêt d'urgence : laisse finir une écriture en cours, puis interdit toutes les suivantes
// sauf celle-ci. `content` vide : rien n'est écrit.
void WriteFinalSettings(const std::string& content);

// Interdit ou autorise les écritures. Pendant une suppression, rien ne doit recréer un fichier.
void Freeze(bool frozen);

// Ajoute une ligne datée au journal d'erreurs.
void Log(const wchar_t* message, unsigned long error = 0);

// Supprime le journal et les fichiers temporaires de l'application, et eux seuls.
void PurgeCache();

// Supprime les réglages enregistrés.
void DeleteSettings();

// ---- fichiers présents

enum class Content : uint8_t { Settings, Journal, Temporary };

struct File {
    Content content;
    std::wstring path;
    uint64_t bytes;
};
std::vector<File> Files();
std::vector<std::wstring> Folders();  // du plus profond au plus haut, s'ils existent

// ---- fichier choisi par l'utilisateur

std::string ReadText(const std::wstring& path, bool* opened = nullptr);
bool WriteText(const std::wstring& path, const std::string& content);

}  // namespace storage
