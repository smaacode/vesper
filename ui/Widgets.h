// Composants de l'interface. Chacun gère son dessin, ses états et ses animations.
#pragma once

#include <windows.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

#include "app/Config.h"
#include "ui/Canvas.h"
#include "ui/Motion.h"
#include "ui/Theme.h"

class Widget {
public:
    Rect bounds;
    bool visible = true;
    const Rect* viewport = nullptr;  // partie visible de la liste qui contient ce composant
    std::wstring hint;  // bulle d'aide, pour un composant qui n'a pas de texte

    virtual ~Widget() = default;
    virtual void Draw(Canvas& canvas) = 0;

    // Vrai si le pointeur est sur le composant. Celui qui laisse des vides entre ses parties les exclut.
    virtual bool Hit(float x, float y) const {
        return bounds.Contains(x, y) && (!viewport || viewport->Contains(x, y));
    }
    // Partie du composant que sa bulle d'aide désigne : lui tout entier, en général.
    virtual Rect HintBox() const { return bounds; }
    virtual bool Enabled() const { return visible; }
    virtual bool IsLink() const { return false; }  // la souris prend la forme d'une main
    virtual void PointerDown(float, float) {}
    virtual void PointerHover(float, float) {}
    virtual void PointerMove(float, float) {}  // pendant l'appui
    virtual void PointerUp() {}  // toujours appelé, après Activate() si le pointeur est resté dessus
    virtual bool Wheel(float /*notches*/) { return false; }  // vrai si la molette a servi
    virtual void Activate() {}  // clic, Espace ou Entrée
    virtual bool Adjust(WPARAM /*vk*/) { return false; }  // flèches, Page préc./suiv., Début, Fin
    virtual void Reveal() {}  // vient de recevoir le focus : se rend visible dans sa liste

    // Saisie de texte : le composant reçoit les caractères au lieu des raccourcis de l'interface.
    virtual bool Editing() const { return false; }
    virtual void Insert(wchar_t) {}
    virtual void Blur() {}  // le focus est parti ailleurs

    // Vrai tant qu'une animation est en cours.
    virtual bool Tick(float dt);

    void SetHover(bool on) { hover_.To(on ? 1.0f : 0.0f); }
    void SetPressed(bool on) { press_.To(on ? 1.0f : 0.0f); }
    void SetFocus(bool on) { focus_.To(on ? 1.0f : 0.0f); }
    bool Hovered() const { return hover_.Target() > 0; }

protected:
    void DrawFocus(Canvas& canvas, const Rect& r, float radius) const;

    motion::Spring hover_{0, motion::kHover};
    motion::Spring press_{0, motion::kPress};
    motion::Spring focus_{0, motion::kHover};
};

// Texte qui change en fondu : l'ancien monte et s'efface, le nouveau prend sa place.
class SwapText {
public:
    void Set(const std::wstring& text, theme::Ink ink = theme::Ink::Text);
    void Snap(const std::wstring& text, theme::Ink ink = theme::Ink::Text);
    const std::wstring& Text() const { return now_.text; }
    bool Tick(float dt) { return swap_.Tick(dt); }
    void Draw(Canvas& canvas, Type type, const Rect& box, Align align, bool block = false) const;

private:
    struct Line {
        std::wstring text;
        theme::Ink ink = theme::Ink::Text;
    };
    Line now_, before_;
    motion::Spring swap_{1, motion::kFade};
};

// Touche de clavier : une face et un chant, qui disparaît quand elle s'enfonce.
struct KeyLook {
    float press = 0;    // 0 relevée, 1 enfoncée
    float lit = 0;      // 1 rouge plein
    float outline = 0;  // 1 contour rouge
    float hover = 0;
    float solid = 1;  // moins de 1 : touche indisponible, fondue dans le panneau
};
Rect DrawKey(Canvas& canvas, const Rect& r, float radius, const KeyLook& look);

// Touches de la séquence, sur l'accueil : témoins de ce que la macro envoie, et choix de la touche de
// départ. Un clic sur une touche la fait jouer en premier ; un point rouge la marque. Un seul composant
// pour les quatre : Tab ne s'y arrête qu'une fois.
class SequencePad : public Widget {
public:
    std::function<void(int)> onChange;  // rang de la touche de départ demandée
    float gap = theme::kKeyGap;         // espace entre deux touches voisines
    // Faux quand une bulle d'aide cacherait une autre touche : la page décrit alors elle-même la
    // touche sous le pointeur, d'après Pointed().
    bool bubble = true;

    // Emplacement de la touche de rang `move`. `bounds` devient le cadre qui les contient toutes.
    void Place(int move, const Rect& cap);
    void SetLabel(int move, const std::wstring& label);
    const std::wstring& Label(int move) const { return caps_[move].label; }
    int First() const { return first_; }
    int Pointed() const { return Hovered() ? pointed_ : -1; }  // rang de la touche sous le pointeur, ou -1
    // Touche de départ du profil, et son sens : il donne la touche suivante, pour le clavier.
    void Select(int first, bool reversed, bool animate);
    // `step` : rang de la touche que la macro tient enfoncée, ou -1. `available` : macro activée.
    void SetLive(int step, bool available);

    bool Hit(float x, float y) const override { return At(x, y) >= 0; }
    Rect HintBox() const override;
    void PointerHover(float x, float y) override { Point(At(x, y)); }
    void PointerDown(float x, float y) override;
    void PointerMove(float x, float y) override { Point(At(x, y)); }
    void PointerUp() override;
    void Activate() override;
    bool Adjust(WPARAM vk) override;  // chaque flèche choisit la touche qui déplace dans sa direction
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    struct Cap {
        Rect box;
        std::wstring label;
        motion::Spring down{0, 0.09f};  // tenue par la macro
        motion::Spring press{0, motion::kPress};
        motion::Spring hover{0, motion::kHover};
        motion::Spring first{0, motion::kFade};  // 1 : touche de départ
    };

    int At(float x, float y) const;  // rang de la touche sous le pointeur, ou -1
    void Point(int move);
    void Describe();
    void Choose(int move);

    Cap caps_[config::kMoves];
    int first_ = 0;
    bool reversed_ = false;
    int pointed_ = -1;  // touche sous le pointeur
    int pressed_ = -1;  // touche sur laquelle le pointeur a appuyé
    bool byPointer_ = false;  // appui venu du pointeur : au clavier, aucune touche n'est visée
    motion::Spring available_{1, motion::kFade};
};

// Champ de raccourci : un clic, puis la touche voulue.
class KeyField : public Widget {
public:
    std::function<void()> onClick;
    float radius = theme::kKeyRadius;
    bool optional = false;  // peut rester vide : le champ n'appelle alors pas l'attention

    void SetName(const std::wstring& name, bool animate);
    void SetListening(bool on);
    void SetPartial(const std::wstring& text);  // modificateurs déjà tenus
    void SetHeld(bool held) { held_.To(held ? 1.0f : 0.0f); }
    void SetAvailable(bool on) {
        available_ = on;
        dim_.To(on ? 1.0f : 0.0f);
    }
    void Refuse() { shake_.Start(); }
    void Flash() {
        flash_.Snap(1);
        flash_.To(0);
    }
    bool Listening() const { return listening_; }
    float Dim() const { return dim_; }  // 1 disponible, 0 indisponible

    bool Enabled() const override { return visible && available_; }
    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    const std::wstring& Label() const;

    std::wstring name_;
    SwapText text_;
    bool listening_ = false;
    bool available_ = true;
    float pulse_ = 0;
    motion::Spring listen_{0, 0.16f};
    motion::Spring held_{0, 0.08f};
    motion::Spring flash_{0, 0.45f};
    motion::Spring dim_{1, motion::kFade};
    motion::Shake shake_;
};

// Choix entre quelques options, avec une pastille qui glisse.
class Segmented : public Widget {
public:
    static constexpr int kMaxOptions = 4;
    std::function<void(int)> onChange;

    void SetLabels(std::initializer_list<std::wstring> labels);
    void Select(int index, bool animate);
    int Selected() const { return selected_; }
    void SetAvailable(bool on) {
        available_ = on;
        dim_.To(on ? 1.0f : 0.0f);
    }

    bool Enabled() const override { return visible && available_; }
    void PointerHover(float x, float y) override;
    void PointerDown(float x, float y) override;
    void PointerUp() override;
    void Activate() override;
    bool Adjust(WPARAM vk) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    void Choose(int index);
    int At(float x) const;

    std::wstring labels_[kMaxOptions];
    int count_ = 2;
    int selected_ = 0;
    int pointed_ = -1;  // option pressée par le pointeur, -1 au clavier
    bool available_ = true;
    motion::Spring dim_{1, motion::kFade};
    motion::Spring optionHover_[kMaxOptions] = {motion::Spring(0, motion::kHover), motion::Spring(0, motion::kHover),
                                                motion::Spring(0, motion::kHover), motion::Spring(0, motion::kHover)};
    motion::Spring left_{0, 0.22f};   // les deux bords n'ont pas la même vitesse :
    motion::Spring right_{1, 0.22f};  // la pastille s'étire dans le sens du mouvement
};

class Slider : public Widget {
public:
    int minimum = 0, maximum = 100;
    std::function<void(int)> onChange;

    void SetValue(int value, bool animate);
    int Value() const { return value_; }

    void PointerDown(float x, float y) override;
    void PointerMove(float x, float y) override;
    void PointerUp() override;
    bool Wheel(float notches) override;
    bool Adjust(WPARAM vk) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    void Follow(float x, bool glide);
    void Change(int value, float seconds);
    float Position(int value) const { return float(value - minimum) / float(maximum - minimum); }

    int value_ = 0;
    float grab_ = 0;  // écart entre le pointeur et le centre du curseur
    motion::Spring position_{0, 0.2f};
    motion::Spring drag_{0, 0.14f};
};

// Interrupteur. Toute la ligne est cliquable ; le bouton est aligné à droite.
class Switch : public Widget {
public:
    std::function<void(bool)> onChange;

    void Set(bool on, bool animate);
    bool On() const { return on_; }

    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool on_ = false;
    motion::Spring knob_{0, 0.18f};
};

class Checkbox : public Widget {
public:
    std::wstring label;
    std::function<void(bool)> onChange;

    void Set(bool on, bool animate);
    bool On() const { return on_; }

    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool on_ = false;
    motion::Spring check_{0, 0.18f};
};

// Petite option qui s'allume ou s'éteint, quand plusieurs tiennent sur la même ligne.
class Chip : public Widget {
public:
    std::wstring label;
    std::function<void(bool)> onChange;

    void Set(bool on, bool animate);
    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool on_ = false;
    motion::Spring lit_{0, 0.16f};
};

// Bouton. Principal (rouge) pour l'action attendue, sobre sinon.
class Button : public Widget {
public:
    std::function<void()> onClick;
    bool small = false;        // texte plus petit, pour une rangée de boutons
    std::wstring shortcut;     // touche qui fait la même chose, affichée à droite

    void Set(const std::wstring& label, bool primary, bool enabled, bool animate);

    bool Enabled() const override { return visible && enabled_; }
    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool enabled_ = true;
    SwapText text_;
    motion::Spring primary_{0, motion::kFade};
    motion::Spring available_{1, motion::kFade};
};

// Valeur choisie, suivie d'un chevron : un clic ouvre la liste. Calée à droite.
class Picker : public Widget {
public:
    std::function<void()> onClick;
    bool next = false;  // passe au suivant au lieu d'ouvrir une liste : le chevron est tourné

    void SetLabel(const std::wstring& label, bool animate);
    void SetOpen(bool open) { open_.To(open ? 1.0f : 0.0f); }

    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    SwapText text_;
    motion::Spring open_{0, motion::kMenu};
};

// Lien dans le texte, souligné au survol.
class TextLink : public Widget {
public:
    std::wstring label;
    Icon lead = Icon::Count;
    Align align = Align::Left;
    std::function<void()> onClick;

    bool IsLink() const override { return true; }
    void Activate() override;
    void Draw(Canvas& canvas) override;
};

// Boutons de la barre : petits à l'œil, larges au clic.
class BarButton : public Widget {
public:
    enum class Kind { Menu, Theme, Minimize, Close } kind = Kind::Close;
    std::function<void()> onClick;

    // Menu : 1 ouvert. Thème : 1 clair.
    void SetState(bool on, bool animate);
    void SetAvailable(bool on) {
        available_ = on;
        dim_.To(on ? 1.0f : 0.0f);
    }

    bool Enabled() const override { return visible && available_; }
    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool available_ = true;
    motion::Spring state_{0, motion::kTheme};
    motion::Spring dim_{1, motion::kFade};
};

// Entrée d'un menu ou d'une liste de sections. Un point rouge marque l'entrée courante.
class MenuItem : public Widget {
public:
    Icon icon = Icon::Count;  // aucune par défaut
    std::wstring label;
    std::function<void()> onClick;

    void SetCurrent(bool on, bool animate = true) {
        current_ = on;
        if (animate) mark_.To(on ? 1.0f : 0.0f);
        else mark_.Snap(on ? 1.0f : 0.0f);
    }
    void SetAvailable(bool on) { available_ = on; }

    bool Enabled() const override { return visible && available_; }
    void Activate() override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    bool current_ = false, available_ = true;
    motion::Spring mark_{0, motion::kFade};
};

// Champ de texte sur une ligne. Entrée ou un clic ailleurs valide, Échap annule.
class TextField : public Widget {
public:
    size_t limit = 64;
    std::function<void(const std::wstring&)> onAccept;
    std::function<void()> onCancel;

    void Edit(const std::wstring& text);  // commence la saisie, texte sélectionné

    bool Editing() const override { return visible; }
    void Insert(wchar_t c) override;
    void Blur() override;
    void PointerDown(float x, float y) override;
    void PointerMove(float x, float y) override;
    bool Adjust(WPARAM vk) override;
    void Draw(Canvas& canvas) override;

private:
    void Move(size_t caret, bool select);
    void Replace(const std::wstring& text);  // remplace la sélection
    size_t Nearest(float x) const;
    size_t First() const { return std::min(caret_, anchor_); }
    size_t Last() const { return std::max(caret_, anchor_); }

    std::wstring text_;
    size_t caret_ = 0, anchor_ = 0;  // la sélection va de l'un à l'autre
    std::vector<float> stops_;       // position de chaque caractère, relevée au dernier dessin
};

// Défilement vertical d'un contenu plus haut que sa zone : position, barre, molette et clavier.
class Scroller : public Widget {
public:
    Rect view;  // zone visible. La barre occupe son bord droit.

    void Resize(float content);  // hauteur du contenu
    float Offset() const { return offset_; }
    void ToTop() { offset_.Snap(0); }
    void Show(float top, float bottom);  // amène une partie du contenu dans la zone visible
    float Overflow() const { return std::max(0.0f, content_ - view.h); }

    bool Enabled() const override { return visible && Overflow() > 0; }
    void PointerDown(float x, float y) override;
    void PointerMove(float x, float y) override;
    void PointerUp() override { grab_ = 0; }
    bool Wheel(float notches) override;
    bool Adjust(WPARAM vk) override;
    bool Tick(float dt) override;
    void Draw(Canvas& canvas) override;

private:
    Rect Thumb() const;
    void ScrollTo(float offset, float seconds);

    float content_ = 0;
    float grab_ = 0;
    motion::Spring offset_{0, 0.16f};
};

// Texte long, ligne par ligne. Une ligne « # … » est un titre.
class ScrollText {
public:
    Scroller scroll;

    void SetText(const std::wstring& text);
    bool Empty() const { return lines_.empty(); }
    void Draw(Canvas& canvas) const;

private:
    std::vector<std::wstring> lines_;
};
