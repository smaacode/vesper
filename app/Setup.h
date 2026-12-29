// Présence de l'application sur ce PC : installation facultative, démarrage avec Windows, et
// suppression. Ce module ne connaît que ce que l'application crée elle-même, y compris sous un ancien
// identifiant ou un ancien nom de fichier (voir config/identite.cmake). Il ne touche ni aux données des
// autres programmes, ni à la corbeille, ni aux journaux et protections de Windows.
#pragma once

#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

namespace setup {

// ---------------------------------------------------------------- inventaire et suppression

enum class Kind : uint8_t {
    Program,    // l'exécutable : celui qui est installé, sinon celui qui tourne
    Shortcut,   // menu Démarrer
    AppEntry,   // « Applications installées » de Windows
    Startup,    // démarrage avec Windows
    Settings,   // réglages et profils
    Journal,    // journal d'erreurs
    Temporary,  // écritures interrompues, restes d'installation ou de mise à jour
    Folder,     // dossiers de l'application, supprimés seulement s'ils sont vides
};

struct Item {
    Kind kind;
    std::wstring path;  // fichier, dossier ou entrée du registre
    uint64_t bytes = 0;
};

enum class Scope : uint8_t {
    Standard,  // retire l'application, garde les réglages et les profils
    Complete,  // retire l'application et toutes ses données
    Reset,     // remise à zéro : efface toutes les données, garde l'application
};

// Ce qui existe en ce moment, vérifié sur le disque et dans le registre.
std::vector<Item> Inventory();
bool Removes(Scope scope, const Item& item);

// Ce qu'un élément est devenu, vérifié après coup.
enum class Fate : uint8_t {
    Gone,
    AtExit,  // ce programme et son dossier : ils partent à la fermeture, voir EraseOnExit()
    Kept,    // gardé, comme demandé
    Shared,  // dossier où se trouvent des fichiers qui ne viennent pas de l'application : laissé en place
    Stuck,   // aurait dû disparaître, et il est encore là
};
struct Outcome {
    Item item;
    Fate fate;
};
std::vector<Outcome> Remove(Scope scope);

// Dernière étape d'une désinstallation : une copie temporaire attend la fin de ce programme,
// l'efface, puis disparaît à son tour. À appeler juste avant de quitter. En cas d'échec, un message
// dit où est le fichier, sauf si `silent`.
bool EraseOnExit(bool silent);
int EraseProgram(const std::wstring& handle, const std::wstring& path, bool silent);  // rôle de cette copie

// ---------------------------------------------------------------- installation

struct Installed {
    std::wstring path;  // vide si l'application n'est pas installée
    std::wstring version;
    std::string hash;   // empreinte SHA-256 relevée à l'installation
};
Installed Find();
bool RunningInstalled();  // ce programme est la copie installée

// Pour l'utilisateur courant, sans droits administrateur : copie le programme, crée son raccourci
// et l'inscrit dans « Applications installées ». Défait tout en cas d'échec ; une mise à jour qui
// échoue laisse la version installée en place.
bool Install();
std::vector<Item> InstallPlan();  // ce que Install() va créer, ou remplacer
bool InstallReplaces(const Item& item);  // cet élément du plan existe déjà : il sera remplacé, non créé
// Ce qu'une mise à jour retire en plus : l'exécutable et le raccourci qu'une version précédente a
// installés sous un autre nom. Vide dans tous les autres cas.
std::vector<Item> InstallRemoves();
bool StartInstalled();  // lance la copie installée, qui attend la fin de celle-ci

std::wstring ProgramPath();  // ce programme

// ---------------------------------------------------------------- démarrage avec Windows

enum class Startup : uint8_t { Off, On, Blocked };  // Blocked : coupé dans les paramètres de Windows
Startup StartsWithWindows();
bool SetStartsWithWindows(bool on);
void RepairStartup();  // suit le programme s'il a été déplacé, et reprend l'inscription d'une ancienne version

}  // namespace setup
