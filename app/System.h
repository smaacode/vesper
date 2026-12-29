// Accès au système : protections du processus, DLL de Windows, ressources intégrées, choix
// d'un fichier et presse-papiers.
#pragma once

#include <windows.h>

#include <string>

namespace sys {

// Protections du processus. À appeler avant toute autre chose.
void Harden();

// Charge une DLL depuis System32 et nulle part ailleurs : un fichier du même nom déposé à côté
// de l'exécutable, dans le dossier Téléchargements par exemple, n'est jamais utilisé.
HMODULE Library(const wchar_t* name);

// Fonction d'une DLL de Windows, ou nullptr si elle n'existe pas sur cette version.
template <class Function>
Function Import(const wchar_t* library, const char* name) {
    const HMODULE module = Library(library);
    return module ? reinterpret_cast<Function>(reinterpret_cast<void*>(GetProcAddress(module, name))) : nullptr;
}

// Ressource intégrée à l'exécutable. Elle reste en mémoire tant que le programme tourne.
struct Blob {
    const void* bytes = nullptr;
    DWORD size = 0;
};
Blob Resource(int id);

std::string ResourceText(int id);

// Démarre COM au premier besoin, sur le thread de l'interface.
bool StartCom();

// Réglages de Windows : thème clair des applications, et langue française.
bool PrefersLightTheme();
bool PrefersFrench();

// Fenêtre « Ouvrir » ou « Enregistrer sous » de Windows. `types` : libellés des choix proposés, tous
// pour l'extension .strafe. Rend faux si l'utilisateur annule ; `type` reçoit le rang du choix.
struct FileChoice {
    std::wstring path;
    int type = 0;
};
bool ChooseFileToOpen(HWND owner, const std::wstring& type, FileChoice& choice);
bool ChooseFileToSave(HWND owner, const std::wstring& name, const std::wstring (&types)[2], FileChoice& choice);

// Presse-papiers, en texte.
std::wstring ReadClipboard(HWND owner);
void WriteClipboard(HWND owner, const std::wstring& text);

std::wstring Widen(const std::string& utf8);

}  // namespace sys
