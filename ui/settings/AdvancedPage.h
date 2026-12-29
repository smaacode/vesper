// Réglages avancés : zone de notification, lancement avec Windows, notifications et installation.
#pragma once

#include "app/Setup.h"
#include "ui/settings/SettingsPage.h"

class AdvancedPage : public SettingsPage {
public:
    struct Handlers {
        std::function<void(bool)> startup;
        std::function<void()> install;
    } on;

    AdvancedPage();

    void Load(const Settings& settings, bool animate) override;
    void SetStartup(setup::Startup state, bool animate);
    void SetInstallation(bool running, const std::wstring& version);  // version installée, vide si aucune

    Reset Restorable() const override { return {&text::kRestoreAdvanced, Category::Advanced}; }

    void Localize() override;
    void Draw(Canvas& canvas) override;

private:
    static constexpr int kAlertCount = 4;

    Switch tray_, startup_, notice_, reset_;
    Chip alerts_[kAlertCount];
    Button install_;
    setup::Startup startupState_ = setup::Startup::Off;
    bool installed_ = false;
    std::wstring installedVersion_;
};
