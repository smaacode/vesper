// Clavier virtuel : rôle de chaque touche, touche de départ de la macro, appuis en direct, et test de la
// macro sans jeu.
#pragma once

#include "ui/Popup.h"
#include "ui/settings/KeyMap.h"
#include "ui/settings/SettingsPage.h"

class KeyboardPage : public SettingsPage {
public:
    struct Handlers {
        std::function<void(Action, uint16_t code)> assign;
        std::function<void(Action)> clear;
        std::function<void(bool)> test;
        std::function<void(bool)> watch;  // la page s'ouvre ou se ferme : les touches sont suivies, ou non
    } on;

    KeyboardPage();

    // Ce que Windows rend des touches simulées, relu à chaque image.
    struct Measure {
        bool testing = false, running = false, inOrder = true;
        uint32_t average = 0, deviation = 0;  // en microsecondes
    };
    void SetMeasure(const Measure& measure);
    void SetSource(std::function<bool(uint16_t)> pressed, std::function<bool(uint16_t)> simulated);
    void Refuse(const std::wstring& reason);

    void Load(const Settings& settings, bool animate) override;
    Reset Restorable() const override { return {&text::kRestoreKeys, Category::Keys}; }
    const text::Text& Footer() const override { return text::kKeyboardFooter; }

    void Localize() override;
    void Shown(bool visible) override;
    bool Ambient() const override { return measure_.running; }
    bool Key(WPARAM vk) override { return roles_.Key(vk); }
    void Pressed(Widget* widget) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;
    void DrawAbove(Canvas& canvas) override { roles_.Draw(canvas); }

private:
    void Arrange();
    void OpenRoles(uint16_t code);
    void Describe();
    std::wstring RolesOf(uint16_t code) const;

    KeyMap map_;
    Button test_;
    Popup roles_;
    std::vector<int> choices_;  // ce que fait chaque entrée du menu
    Settings settings_;
    uint16_t edited_ = key::kNone;
    Measure measure_;
    SwapText status_;
    std::wstring refusal_;
    float refusedFor_ = 0;
};
