// Accueil. À gauche la macro elle-même, dessinée comme le coin gauche d'un clavier et comme le
// logo : la touche à maintenir, puis celles qu'elle joue, dont celle par laquelle elle commence. À droite,
// quand et à quelle vitesse.
#pragma once

#include <functional>

#include "app/Settings.h"
#include "ui/DirectionButton.h"
#include "ui/Popup.h"
#include "ui/ShortcutRow.h"
#include "ui/StatusLine.h"
#include "ui/View.h"

class MainView : public View, public ShortcutPage {
public:
    struct Handlers {
        std::function<void(Action)> capture;
        std::function<void(bool)> direction;  // vrai : dans l'autre sens
        std::function<void(int)> first;       // rang de la touche de départ
        std::function<void(Mode)> mode;
        std::function<void(int)> delay;
        std::function<void(bool)> armed;
        std::function<void(size_t)> profile;
        std::function<void()> manage;  // ouvre la gestion des profils
    } on;

    MainView();

    void Load(const Settings& settings, bool animate);
    void SetLive(const Live& live);
    ShortcutRow* Row(Action action) override { return action == Action::Strafe ? &strafe_ : nullptr; }

    void Localize() override;
    void Shown(bool visible) override;
    void Draw(Canvas& canvas) override;
    void DrawAbove(Canvas& canvas) override { profiles_.Draw(canvas); }
    bool Tick(float dt) override;
    bool Ambient() const override { return live_.running || strafe_.field.Listening(); }
    bool Key(WPARAM vk) override { return profiles_.Key(vk); }
    void Pressed(Widget* widget) override;

private:
    void Arrange();
    void OpenProfiles();
    void SetDelay(int milliseconds, bool animate);
    void Refresh(bool animate);  // textes et bouton, d'après l'état
    void DrawSpeed(Canvas& canvas);

    ShortcutRow strafe_;
    SequencePad sequence_;
    DirectionButton direction_;
    Segmented mode_;
    Button arm_;
    Slider speed_;
    Picker profile_;
    Popup profiles_;
    StatusLine status_;

    Live live_;
    std::vector<std::wstring> names_;
    size_t active_ = 0;
    bool toggleMode_ = false;
    bool listening_ = false;
    int pointed_ = -1;  // touche de la séquence sous le pointeur, décrite dans la ligne d'aide
    int delay_ = config::kDelayDefault;
    std::wstring killName_;

    SwapText hint_;
    motion::Spring tooFast_{0, 0.22f};
};
