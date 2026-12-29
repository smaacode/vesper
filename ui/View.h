// Un écran : une liste de composants et la manière de les disposer.
#pragma once

#include <functional>
#include <vector>

#include "ui/Canvas.h"
#include "ui/Motion.h"
#include "ui/Widgets.h"

class View {
public:
    virtual ~View() = default;

    virtual void Draw(Canvas& canvas) = 0;
    // Ce qui passe au-dessus de tout le reste, cadre compris : les menus déroulants.
    virtual void DrawAbove(Canvas& /*canvas*/) {}

    // Textes de l'écran, à reprendre quand la langue ou la disposition du clavier change.
    virtual void Localize() {}

    // L'écran vient d'apparaître, ou d'être quitté.
    virtual void Shown(bool /*visible*/) {}

    // Avance les animations. Vrai tant que quelque chose bouge.
    virtual bool Tick(float dt) {
        bool moving = false;
        for (Widget* w : widgets_) moving |= w->Tick(dt);
        return moving;
    }

    // Vrai pendant une animation sans fin (macro en cours, attente d'une touche) : sa cadence
    // est limitée, même sur un écran rapide.
    virtual bool Ambient() const { return false; }

    // Composant activé par Entrée quand aucun n'a le focus.
    virtual Widget* Default() { return nullptr; }

    // Touche ou molette non utilisée par le composant actif. Vrai si l'écran s'en est servi.
    virtual bool Key(WPARAM /*vk*/) { return false; }
    virtual bool Wheel(float /*notches*/) { return false; }

    // Un bouton de souris vient d'être pressé, sur `widget` ou à côté de tout (nullptr).
    virtual void Pressed(Widget* /*widget*/) {}

    // Dans l'ordre de la touche Tab.
    const std::vector<Widget*>& Widgets() const { return widgets_; }

    // Composant sous le pointeur. Le dernier de la liste est au-dessus des autres.
    Widget* At(float x, float y) const {
        const auto& widgets = Widgets();
        for (size_t i = widgets.size(); i-- > 0;)
            if (widgets[i]->Enabled() && widgets[i]->Hit(x, y)) return widgets[i];
        return nullptr;
    }

    // Prévenu quand la liste des composants change, pour l'écran qui contient celui-ci.
    std::function<void()> onArrange;
    // Donne le focus du clavier à un composant de cet écran, ou à aucun.
    std::function<void(Widget*)> onFocus;

protected:
    static void DrawAll(Canvas& canvas, const std::vector<Widget*>& widgets) {
        for (Widget* w : widgets)
            if (w->visible) w->Draw(canvas);
    }
    void Arranged() const {
        if (onArrange) onArrange();
    }
    void Focus(Widget* widget) const {
        if (onFocus) onFocus(widget);
    }

    std::vector<Widget*> widgets_;
};

// Passage d'un écran à un autre au même endroit : l'ancien s'efface, le nouveau prend sa place.
class Pager {
public:
    View* Current() const { return view_; }

    // `direction` : 1 vers la suite, -1 en arrière. Le contenu glisse dans ce sens.
    void Show(View* next, float direction, bool animate) {
        if (next == view_) return;
        previous_ = animate ? view_ : nullptr;
        if (view_) view_->Shown(false);
        view_ = next;
        direction_ = direction;
        if (view_) {
            view_->Shown(true);
            view_->Tick(10);  // ce qui a changé pendant qu'il était caché n'a pas à être animé
        }
        turn_.Snap(previous_ ? 0.0f : 1.0f);
        turn_.To(1);
    }

    bool Tick(float dt) {
        const bool moving = view_ && view_->Tick(dt);
        const bool turning = turn_.Tick(dt);
        if (turn_ >= 1) previous_ = nullptr;
        return moving || turning;
    }

    void Draw(Canvas& canvas) const {
        const float t = motion::Clamp01(turn_);
        if (previous_) {
            Canvas::Group group(canvas, motion::Clamp01(1 - t / 0.45f), -direction_ * 8 * t);
            previous_->Draw(canvas);
        }
        if (view_) {
            Canvas::Group group(canvas, motion::Clamp01((t - 0.25f) / 0.75f), direction_ * 10 * (1 - t));
            view_->Draw(canvas);
        }
    }

private:
    View* view_ = nullptr;
    View* previous_ = nullptr;
    float direction_ = 1;
    motion::Spring turn_{1, motion::kPage};
};
