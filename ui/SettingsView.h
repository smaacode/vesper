// Paramètres : la liste des sections à gauche, la section choisie à droite.
#pragma once

#include <functional>

#include "ui/ShortcutRow.h"
#include "ui/View.h"
#include "ui/settings/AdvancedPage.h"
#include "ui/settings/DiagnosticsPage.h"
#include "ui/settings/InterfacePage.h"
#include "ui/settings/KeyboardPage.h"
#include "ui/settings/KeysPage.h"
#include "ui/settings/ProfilesPage.h"
#include "ui/settings/RemovalPage.h"

enum class Section { Profiles, Keys, Keyboard, Interface, Advanced, Diagnostics, Removal, Count };

class SettingsView : public View {
public:
    ProfilesPage profiles;
    KeysPage keys;
    KeyboardPage keyboard;
    InterfacePage interface_;
    AdvancedPage advanced;
    DiagnosticsPage diagnostics;
    RemovalPage removal;

    std::function<void(Category)> onRestore;
    std::function<void()> onSection;  // une autre section est affichée

    SettingsView();

    void Open(Section section, bool animate);
    Section Current() const { return section_; }

    void Load(const Settings& settings, bool animate);
    void SetEdit(const std::function<void(const SettingsPage::Change&)>& edit);
    void SetSaved(bool saved);
    // Message bref au bas de la page : résultat d'une action.
    void Say(const std::wstring& message);

    void Localize() override;
    void Shown(bool visible) override;
    bool Ambient() const override { return pager_.Current()->Ambient(); }
    bool Key(WPARAM vk) override;
    bool Wheel(float notches) override { return pager_.Current()->Wheel(notches); }
    void Pressed(Widget* widget) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;
    void DrawAbove(Canvas& canvas) override { pager_.Current()->DrawAbove(canvas); }

private:
    static constexpr int kSections = int(Section::Count);

    SettingsPage& Page() const { return *pages_[int(section_)]; }
    void Arrange();
    void UpdateRestore();
    void UpdateFooter();

    SettingsPage* pages_[kSections];
    MenuItem items_[kSections];
    Section section_ = Section::Profiles;
    Pager pager_;

    TextLink restore_;
    float confirmFor_ = 0;  // temps restant pour confirmer par un second clic
    SwapText footer_;
    std::wstring message_;
    float messageFor_ = 0;
    bool saved_ = true;
};
