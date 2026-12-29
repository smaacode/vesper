// Macro clavier configurable, pour les environnements qui autorisent les macros.
// Tous droits réservés, voir LICENSE.txt.
//
// Options de la ligne de commande, posées par l'application elle-même :
//   /demarrage                ouverte par Windows au démarrage : fenêtre réduite
//   /desinstaller             ouvre la page Désinstallation
//   /desinstaller /silencieux désinstallation standard, sans question ni fenêtre
//   /apres <processus>        attend la fin de ce processus avant de démarrer
//   /retirer <handle> <copie> dernière étape d'une désinstallation, voir setup::EraseProgram
#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <exception>
#include <memory>
#include <vector>

#include "app/App.h"
#include "app/Config.h"
#include "app/Setup.h"
#include "app/Storage.h"
#include "app/System.h"

namespace {

// Même en cas de plantage, aucune touche ne doit rester enfoncée.
LONG WINAPI OnCrash(EXCEPTION_POINTERS*) {
    MacroEngine::ReleaseEverything();
    return EXCEPTION_CONTINUE_SEARCH;
}

// Mémoire épuisée, par exemple : le programme s'arrête, mais jamais avec une touche enfoncée.
[[noreturn]] void OnTerminate() {
    MacroEngine::ReleaseEverything();
    TerminateProcess(GetCurrentProcess(), 3);
    for (;;) Sleep(INFINITE);
}

class Arguments {
public:
    Arguments() {
        int count = 0;
        if (wchar_t** list = CommandLineToArgvW(GetCommandLineW(), &count)) {
            values_.assign(list + 1, list + std::max(count, 1));
            LocalFree(static_cast<void*>(list));
        }
    }
    bool Has(const wchar_t* name) const { return Find(name) < values_.size(); }
    // Valeur placée `rank` mots après l'option, ou vide.
    std::wstring After(const wchar_t* name, size_t rank = 1) const {
        const size_t at = Find(name) + rank;
        return at < values_.size() ? values_[at] : std::wstring();
    }

private:
    size_t Find(const wchar_t* name) const {
        return size_t(std::find(values_.begin(), values_.end(), name) - values_.begin());
    }
    std::vector<std::wstring> values_;
};

// Nombre entier positif, ou 0.
DWORD Number(const std::wstring& text) {
    DWORD value = 0;
    for (wchar_t c : text) {
        if (c < L'0' || c > L'9' || text.size() > 10) return 0;
        value = value * 10 + DWORD(c - L'0');
    }
    return value;
}

void WaitForProcess(DWORD id, DWORD milliseconds) {
    const HANDLE process = id ? OpenProcess(SYNCHRONIZE, FALSE, id) : nullptr;
    if (!process) return;
    WaitForSingleObject(process, milliseconds);
    CloseHandle(process);
}

// Fenêtre de l'instance déjà lancée. Elle peut être encore en train de s'ouvrir.
HWND RunningWindow() {
    for (int attempt = 0; attempt < 20; ++attempt) {
        if (const HWND window = FindWindowW(Window::kClassName, nullptr)) return window;
        Sleep(100);
    }
    return nullptr;
}

DWORD ProcessOf(HWND window) {
    DWORD id = 0;
    if (window) GetWindowThreadProcessId(window, &id);
    return id;
}

// Une seule application à la fois : deux instances enverraient les touches en double.
void ShowRunningInstance(bool uninstall) {
    const HWND window = RunningWindow();
    if (!window) return;
    AllowSetForegroundWindow(ProcessOf(window));
    PostMessageW(window, App::ShowMessage(), uninstall ? 1 : 0, 0);
}

int UninstallSilently() {
    bool clean = true, last = false;
    for (const setup::Outcome& outcome : setup::Remove(setup::Scope::Standard)) {
        clean = clean && outcome.fate != setup::Fate::Stuck;
        last = last || outcome.fate == setup::Fate::AtExit;
    }
    return clean && (!last || setup::EraseOnExit(true)) ? 0 : 1;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    sys::Harden();
    const Arguments arguments;

    if (arguments.Has(L"/retirer")) {
        text::Current() = arguments.Has(L"/en") ? text::Language::English : text::Language::French;
        return setup::EraseProgram(arguments.After(L"/retirer"), arguments.After(L"/retirer", 2),
                                   arguments.Has(L"/silencieux"));
    }
    WaitForProcess(Number(arguments.After(L"/apres")), 10000);

    const bool uninstall = arguments.Has(L"/desinstaller");
    const bool silent = uninstall && arguments.Has(L"/silencieux");
    const HANDLE instance = CreateMutexW(nullptr, TRUE, config::kInstanceMutex);
    if (instance && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (!silent) {
            ShowRunningInstance(uninstall);
            CloseHandle(instance);
            return 0;
        }
        // L'instance ouverte se ferme normalement, touches relâchées et réglages enregistrés.
        const HWND window = RunningWindow();
        const DWORD process = ProcessOf(window);
        if (window) PostMessageW(window, WM_CLOSE, 0, 0);
        WaitForProcess(process, 10000);
    }
    SetUnhandledExceptionFilter(OnCrash);
    std::set_terminate(OnTerminate);

    int code = 0;
    if (silent) {
        code = UninstallSilently();
    } else {
        App::Launch launch;
        launch.withWindows = arguments.Has(L"/demarrage");
        launch.uninstall = uninstall;
        code = std::make_unique<App>()->Run(launch);
    }
    if (instance) CloseHandle(instance);
    return code;
}
