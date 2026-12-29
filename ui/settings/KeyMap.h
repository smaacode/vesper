// Clavier dessiné : chaque touche montre son rôle et s'enfonce quand l'utilisateur ou la macro
// l'appuie ; un point marque celle par laquelle la macro commence. Un seul composant pour tout le
// clavier : Tab ne s'arrête pas sur chaque touche.
#pragma once

#include <functional>
#include <vector>

#include "app/Settings.h"
#include "ui/Widgets.h"

class KeyMap : public Widget {
public:
    std::function<void(uint16_t code)> onPick;
    std::function<void()> onPoint;                   // la touche désignée a changé
    std::function<bool(uint16_t)> pressed, simulated;  // enfoncée par l'utilisateur, par la macro

    // Dessine le clavier sur toute la largeur de `area`, à partir de son bord haut.
    void Place(const Rect& area);
    // Reprend la disposition, les lettres et les rôles.
    void Load(const Settings& settings);

    uint16_t Pointed() const;  // touche sous la souris ou choisie au clavier, ou key::kNone
    Rect BoundsOf(uint16_t code) const;

    void PointerHover(float x, float y) override { Point(At(x, y)); }
    void PointerDown(float x, float y) override;
    void Activate() override;
    bool Adjust(WPARAM vk) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    enum class Mark : uint8_t { None, Strafe, Move, Shortcut };

    struct Key {
        uint16_t code;
        Rect place;          // en unités de clavier
        float shoulder = 0;  // touche Entrée européenne : débord de la rangée du haut, à gauche
        std::wstring label;
        Mark mark = Mark::None;
        bool first = false;  // touche de départ de la macro
        bool down = false, played = false;
        motion::Spring press{0, motion::kPress}, lit{0, 0.12f}, hover{0, motion::kHover};
    };

    void Build(bool ansi);
    Rect BoxOf(const Key& key) const;
    int At(float x, float y) const;
    void Point(int index);
    void DrawKeyCap(Canvas& canvas, const Key& key) const;

    std::vector<Key> keys_;
    float unit_ = 1;
    int pointed_ = -1, pressing_ = -1;
    bool ansi_ = false;
};
