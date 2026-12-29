// Écran de chargement : le logo, entouré d'un anneau de petits points qui tourne lentement. Une
// lumière en fait le tour, et chaque point s'éclaire à son passage avant de s'éteindre en traîne.
// Puis le logo rejoint sa place dans la barre, et l'écran attendu apparaît dessous.
//
// L'application est déjà prête pendant qu'il joue : un clic ou une touche le passe. Animations
// réduites ou coupées, il n'est pas affiché.
#pragma once

#include "ui/View.h"

class SplashView : public View {
public:
    // `logo` : place du logo dans la barre de navigation, où il va se poser à la fin.
    void Start(const Rect& logo, float width, float height);
    void Resize(float width, float height);
    void Skip();  // la sortie commence aussitôt

    bool Active() const { return active_; }
    bool Leaving() const { return leaving_; }
    float Reveal() const;  // opacité de l'interface pendant la sortie

    void Draw(Canvas& canvas) override;
    bool Tick(float dt) override;

private:
    void DrawRing(Canvas& canvas, float leave) const;

    Rect target_;
    float centerX_ = 0, centerY_ = 0;
    float size_ = 1;  // plus petit dans la fenêtre compacte
    bool active_ = false;
    bool leaving_ = false;
    float time_ = 0;   // depuis l'apparition
    float leave_ = 0;  // depuis le début de la sortie
    float light_ = 0;  // position de la lumière, en tours
};
