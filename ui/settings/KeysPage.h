// Touches : la touche de strafe, les déplacements et leur sens, les raccourcis et les lettres affichées.
#pragma once

#include "ui/DirectionButton.h"
#include "ui/ShortcutRow.h"
#include "ui/settings/SettingsPage.h"

class KeysPage : public SettingsPage, public ShortcutPage {
public:
    std::function<void(Action)> onCapture;

    KeysPage();

    void Load(const Settings& settings, bool animate) override;
    ShortcutRow* Row(Action action) override { return &shortcuts_[int(action)]; }

    Reset Restorable() const override { return {&text::kRestoreKeys, Category::Keys}; }

    void Localize() override;
    bool Ambient() const override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    const ShortcutRow& MovesNote() const;

    ShortcutRow shortcuts_[kActions];
    DirectionButton direction_;
    TextLink clear_;
    Segmented legends_;
    std::wstring legendsNote_;
};
