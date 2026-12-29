// Menu déroulant : des entrées sur une ou plusieurs colonnes, posées par-dessus la page. Le même
// sert au menu principal, au choix d'un profil et au rôle d'une touche.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ui/Widgets.h"

class Popup {
public:
    static constexpr int kMax = 17;  // seize profiles, et « Gérer les profils »

    struct Entry {
        std::wstring label;
        Icon icon = Icon::Count;
        bool current = false;
        bool enabled = true;
    };

    std::function<void(int)> onChoose;
    std::function<void()> onChange;          // ouvert ou fermé : la page refait sa liste de composants
    std::function<void(Widget*)> onFocus;

    void Set(const std::vector<Entry>& entries, int columns, float itemWidth, float itemHeight);
    Rect Size() const;  // largeur et hauteur, à partir de (0, 0)

    void Open(float x, float y);  // coin haut gauche
    void Close();
    bool IsOpen() const { return open_; }

    void AddTo(std::vector<Widget*>& widgets);
    bool Contains(const Widget* widget) const;

    bool Key(WPARAM vk);  // flèches et Échap
    bool Tick(float dt);
    void Draw(Canvas& canvas);

private:
    void Place(float x, float y);
    void Move(int step);

    MenuItem items_[kMax];
    int count_ = 0, columns_ = 1, pointed_ = 0;
    float width_ = 0, height_ = 0;
    Rect frame_;
    bool open_ = false;
    motion::Spring shown_{0, motion::kMenu};
};
