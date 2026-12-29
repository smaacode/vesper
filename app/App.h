// Relie les réglages, le moteur de macro, l'interface et ce que l'application installe sur le PC.
#pragma once

#include "app/Diagnostics.h"
#include "app/Settings.h"
#include "app/Setup.h"
#include "app/Tray.h"
#include "input/InputThread.h"
#include "input/MacroEngine.h"
#include "ui/CompactView.h"
#include "ui/ConfirmView.h"
#include "ui/CreditsView.h"
#include "ui/MainView.h"
#include "ui/Navigation.h"
#include "ui/NoticeView.h"
#include "ui/SettingsView.h"
#include "ui/SplashView.h"
#include "ui/UpdatesView.h"
#include "ui/Window.h"

class App {
public:
    struct Launch {
        bool withWindows = false;  // ouverte par Windows au démarrage : fenêtre réduite
        bool uninstall = false;    // ouverte depuis « Applications installées », pour être retirée
    };
    int Run(const Launch& launch);

    // Message qu'une seconde instance envoie à la première. wParam : 1 pour la désinstallation, sinon 0.
    static UINT ShowMessage();

private:
    // ---- liaisons
    void ConnectWindow();
    void ConnectPages();
    void ConnectHome();
    void ConnectSettings();
    void OnMessage(UINT message, WPARAM w, LPARAM l);
    void OnPage(Page page);
    void OnOpened();
    void AcceptNotice(bool hideNextTime);
    void RefreshLive();
    void RefreshUsage();

    // ---- réglages
    void Commit();               // réglages modifiés : appliqués tout de suite, enregistrés juste après
    void Apply(bool animate);    // met tout le reste en accord avec eux
    void ApplyTheme(bool animate);
    void FitWindow();
    void Save();
    void Restore(Category category);

    // ---- profils
    void SelectProfile(size_t index);
    void AddProfile(bool copy);
    void AskDeleteProfile();
    template <class Ask>
    bool AskFile(Ask ask);
    void ImportFile();
    void ExportFile();

    // ---- touches
    void BeginCapture(Action action);
    void EndCapture();
    void OnCaptured(const Shortcut& shortcut);
    void Assign(Action action, uint16_t code);

    // ---- zone de notification
    void Announce(Alert kind, const std::wstring& message, tray::Cue cue);
    void ShowTrayMenu();
    void UpdateTrayTip();

    // ---- installation et suppression
    void AskInstall();
    void AskRemoval(setup::Scope scope);
    void RemoveNow(setup::Scope scope);
    void StartOver();
    void BackToSettings() { navigation_.Go(Page::Settings); }
    DiagnosticsPage::Findings CheckFiles();

    void Shutdown();

    Settings settings_;
    MacroEngine engine_;
    InputThread input_{engine_};
    tray::Icon tray_;
    UsageMeter meter_;

    Window window_;
    SplashView splash_;
    Navigation navigation_;
    MainView main_;
    CompactView compact_;
    SettingsView settingsView_;
    UpdatesView updates_;
    CreditsView credits_;
    LicensesView licenses_;
    NoticeView notice_;
    ConfirmView confirm_;
    ShortcutPage* const shortcutPages_[3] = {&main_, &compact_, &settingsView_.keys};

    bool started_ = false;
    bool ready_ = false;  // avertissement validé
    bool closing_ = false;
    bool unsaved_ = false;
    bool light_ = false;
    bool onTop_ = false;
    bool refused_ = false;  // Windows a refusé les touches simulées
    bool erase_ = false;    // le programme doit disparaître après sa fermeture
    bool capturing_ = false;
    Action captureAction_ = Action::Strafe;
};
