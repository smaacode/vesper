// Sens de la macro : une flèche qui tourne comme les touches s'enchaînent sur l'accueil. Un clic la
// retourne. Partagé par les deux tailles de l'accueil et par la page des touches.
#pragma once

#include <functional>

#include "app/Settings.h"
#include "ui/Widgets.h"

class DirectionButton : public Widget {
public:
    std::function<void(bool)> onChange;  // vrai : dans l'autre sens
    float icon = 16;
    bool framed = true;  // faux là où la place manque : l'icône seule

    // Affiche le sens du profil. La bulle d'aide donne l'ordre qu'un clic ferait jouer.
    void Load(const Profile& profile, bool animate);

    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool reversed_ = false;
    motion::Spring turn_{0, 0.26f};  // 0 : sens d'origine, 1 : l'autre
};
