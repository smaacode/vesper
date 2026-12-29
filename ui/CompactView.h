// Accueil compact, à garder dans un coin de l'écran : l'état, le profil, les touches, celle de départ, leur
// sens et la vitesse.
#pragma once

#include <functional>

#include "app/Settings.h"
#include "ui/DirectionButton.h"
#include "ui/ShortcutRow.h"
#include "ui/StatusLine.h"
#include "ui/View.h"

class CompactView : public View, public ShortcutPage {
public:
    struct Handlers {
        std::function<void(Action)> capture;
        std::function<void(bool)> direction;  // vrai : dans l'autre sens
        std::function<void(int)> first;       // rang de la touche de départ
        std::function<void(bool)> armed;
        std::function<void(size_t)> profile;
    } on;

    CompactView();

    void Load(const Settings& settings, bool animate);
    void SetLive(const Live& live);
    ShortcutRow* Row(Action action) override { return action == Action::Strafe ? &strafe_ : nullptr; }

    void Localize() override;
    void Draw(Canvas& canvas) override;
    bool Tick(float dt) override;
    bool Ambient() const override { return live_.running || strafe_.field.Listening(); }

private:
    ShortcutRow strafe_;
    SequencePad sequence_;
    DirectionButton direction_;
    Picker profile_;
    Switch arm_;
    StatusLine status_;

    Live live_;
    size_t active_ = 0, count_ = 1;
    int delay_ = config::kDelayDefault;
};
