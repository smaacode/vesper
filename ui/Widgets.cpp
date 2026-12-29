#include "ui/Widgets.h"

#include <algorithm>
#include <cmath>

#include "app/System.h"
#include "ui/Strings.h"

using namespace theme;

namespace {

// Pendant un fondu vers le rouge, la légende devient blanche d'un coup : elle reste lisible.
constexpr float kInkSwitch = 0.6f;

constexpr float kDisabled = 0.38f;  // opacité d'un texte indisponible
constexpr float kIconSize = 16;
constexpr float kSmallHeight = 30;  // en dessous, une touche s'enfonce de moitié moins

// Voile posé au survol et à l'appui.
void Veil(Canvas& canvas, const Rect& r, float radius, float hover, float press) {
    canvas.Fill(r, radius, Colors().text, 0.06f * hover + 0.05f * press);
}

}  // namespace

// ---------------------------------------------------------------- base

bool Widget::Tick(float dt) {
    const bool hover = hover_.Tick(dt);
    const bool press = press_.Tick(dt);
    const bool focus = focus_.Tick(dt);
    return hover || press || focus;
}

void Widget::DrawFocus(Canvas& canvas, const Rect& r, float radius) const {
    canvas.Stroke(r.Inflate(3), radius + 3, Colors().text, 1.5f, focus_);
}

// ---------------------------------------------------------------- texte en fondu

void SwapText::Set(const std::wstring& text, Ink ink) {
    if (text == now_.text) {
        now_.ink = ink;
        return;
    }
    before_ = now_;
    now_ = {text, ink};
    swap_.Snap(0);
    swap_.To(1);
}

void SwapText::Snap(const std::wstring& text, Ink ink) {
    now_ = {text, ink};
    swap_.Snap(1);
}

void SwapText::Draw(Canvas& canvas, Type type, const Rect& box, Align align, bool block) const {
    const float t = motion::Clamp01(swap_);
    const auto line = [&](const Line& l, float alpha, float dy) {
        const Rect r = box.Offset(0, dy);
        if (block) canvas.TextBlock(type, l.text, r, Color(l.ink), alpha);
        else if (align == Align::Center) canvas.TextFit(type, l.text, r, Color(l.ink), alpha);
        else if (align == Align::Left) canvas.TextClip(type, l.text, r, Color(l.ink), alpha);
        else canvas.Text(type, l.text, r, align, Color(l.ink), alpha);
    };
    // L'ancien texte est presque parti quand le nouveau arrive : les deux ne se lisent jamais ensemble.
    if (t < 1) line(before_, motion::Clamp01(1 - t / 0.4f), -5 * t);
    line(now_, motion::Clamp01((t - 0.3f) / 0.7f), 5 * (1 - t));
}

// ---------------------------------------------------------------- touches

Rect DrawKey(Canvas& canvas, const Rect& r, float radius, const KeyLook& look) {
    const Palette& c = Colors();
    const float press = motion::Clamp01(look.press), lit = motion::Clamp01(look.lit);
    const float travel = canvas.Snap(r.h < kSmallHeight ? kKeyTravel / 2 : kKeyTravel);
    const Rect rest = canvas.Crisp(r);
    const Rect base = rest.Offset(0, travel);
    const Rect face = rest.Offset(0, travel * press);
    const auto ink = [&](uint32_t color) { return Mix(c.surface, color, look.solid); };

    canvas.Fill(base, radius, ink(Mix(c.edge, Mix(c.accent, 0x000000, 0.35f), lit)));
    canvas.Fill(face, radius, ink(Mix(Mix(c.key, c.text, 0.05f * look.hover), c.accent, lit)));
    canvas.Stroke(face, radius, ink(Mix(Mix(c.border, c.text, 0.08f + 0.10f * look.hover), c.accent,
                                        std::max(lit, look.outline))),
                  1 + 0.5f * look.outline);
    return face;
}

// ---------------------------------------------------------------- touches de la séquence

void SequencePad::Place(int move, const Rect& cap) {
    caps_[move].box = cap;
    float left = cap.x, top = cap.y, right = cap.Right(), bottom = cap.Bottom();
    for (const Cap& placed : caps_) {
        if (placed.box.w <= 0) continue;
        left = std::min(left, placed.box.x);
        top = std::min(top, placed.box.y);
        right = std::max(right, placed.box.Right());
        bottom = std::max(bottom, placed.box.Bottom());
    }
    bounds = {left, top, right - left, bottom - top};
}

void SequencePad::SetLabel(int move, const std::wstring& label) {
    caps_[move].label = label;
    Describe();
}

void SequencePad::Select(int first, bool reversed, bool animate) {
    first_ = first >= 0 && first < config::kMoves ? first : 0;
    reversed_ = reversed;
    for (int i = 0; i < config::kMoves; ++i) {
        const float mark = i == first_ ? 1.0f : 0.0f;
        if (animate) caps_[i].first.To(mark);
        else caps_[i].first.Snap(mark);
    }
    Describe();
}

void SequencePad::SetLive(int step, bool available) {
    // L'appui est franc, le relâchement traîne un peu : on lit le rythme même à grande vitesse.
    for (int i = 0; i < config::kMoves; ++i) caps_[i].down.To(i == step ? 1.0f : 0.0f, i == step ? 0.03f : 0.14f);
    available_.To(available ? 1.0f : 0.0f);
}

// Chaque touche prend la moitié de l'espace qui la sépare de sa voisine : passer de l'une à l'autre ne
// fait pas disparaître la bulle d'aide.
int SequencePad::At(float x, float y) const {
    for (int i = 0; i < config::kMoves; ++i)
        if (caps_[i].box.Inflate(gap / 2).Contains(x, y)) return i;
    return -1;
}

void SequencePad::Point(int move) {
    if (move == pointed_) return;
    pointed_ = move;
    Describe();
}

// Bulle d'aide de la touche désignée : ce qu'un clic ferait, ou ce qu'elle est déjà.
void SequencePad::Describe() {
    hint = !bubble || pointed_ < 0 ? std::wstring()
           : pointed_ == first_    ? std::wstring(text::kStartKey)
                                   : text::kStartWith.Get() + caps_[pointed_].label;
}

Rect SequencePad::HintBox() const { return pointed_ >= 0 ? caps_[pointed_].box : bounds; }

void SequencePad::PointerDown(float x, float y) {
    Point(At(x, y));
    pressed_ = pointed_;
    byPointer_ = true;
}

void SequencePad::PointerUp() {
    pressed_ = -1;
    byPointer_ = false;
}

// Le réglage revient par Select(), une fois appliqué : les deux tailles de l'accueil et le clavier
// virtuel montrent donc la même touche de départ.
void SequencePad::Choose(int move) {
    if (move == first_ || move < 0 || move >= config::kMoves) return;
    if (onChange) onChange(move);
}

void SequencePad::Activate() {
    // Au clavier, le départ passe à la touche jouée ensuite. À la souris, à la touche cliquée, si le
    // bouton est relâché sur elle.
    if (!byPointer_) Choose(config::NextMove(first_, reversed_));
    else if (pressed_ >= 0 && pressed_ == pointed_) Choose(pressed_);
}

bool SequencePad::Adjust(WPARAM vk) {
    // Dans l'ordre de la séquence : avancer, gauche, reculer, droite.
    constexpr WPARAM kArrows[config::kMoves] = {VK_UP, VK_LEFT, VK_DOWN, VK_RIGHT};
    for (int i = 0; i < config::kMoves; ++i) {
        if (vk != kArrows[i]) continue;
        Choose(i);
        return true;
    }
    return false;
}

bool SequencePad::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    for (int i = 0; i < config::kMoves; ++i) {
        Cap& cap = caps_[i];
        // Au clavier, c'est la touche de départ qui s'enfonce : c'est elle que l'appui déplace.
        const bool aimed = byPointer_ ? i == pressed_ && i == pointed_ : i == first_;
        cap.press.To(aimed && press_.Target() > 0 ? 1.0f : 0.0f);
        cap.hover.To(i == pointed_ && Hovered() ? 1.0f : 0.0f);
        moving |= cap.down.Tick(dt);
        moving |= cap.press.Tick(dt);
        moving |= cap.hover.Tick(dt);
        moving |= cap.first.Tick(dt);
    }
    moving |= available_.Tick(dt);
    return moving;
}

void SequencePad::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    DrawFocus(canvas, caps_[first_].box, kKeyRadius);
    for (const Cap& cap : caps_) {
        KeyLook look;
        look.lit = motion::Clamp01(cap.down);
        look.press = std::max(look.lit, motion::Clamp01(cap.press));
        look.hover = cap.hover;
        const Rect face = DrawKey(canvas, cap.box, kKeyRadius, look);
        const bool white = look.lit > kInkSwitch;
        canvas.Text(Type::Key, cap.label, face, Align::Center, white ? c.onAccent : c.text,
                    white ? 1 : motion::Lerp(kDisabled, 1, available_));
        // Touche de départ : le point rouge qui marque partout l'entrée courante. Il suit la face.
        const float mark = motion::Clamp01(cap.first);
        const bool small = cap.box.h < 40;
        if (mark > 0.01f)
            canvas.Circle(face.Right() - (small ? 6.5f : 8), face.y + (small ? 6.5f : 8), (small ? 2.0f : 2.5f) * mark,
                          white ? c.onAccent : c.accent, mark);
    }
}

// ---------------------------------------------------------------- champ de raccourci

const std::wstring& KeyField::Label() const {
    static std::wstring unset;
    if (!name_.empty()) return name_;
    unset = text::kUnset;
    return unset;
}

void KeyField::SetName(const std::wstring& name, bool animate) {
    name_ = name;
    if (listening_) return;
    if (animate) text_.Set(Label());
    else text_.Snap(Label());
}

void KeyField::SetListening(bool on) {
    if (listening_ == on) return;
    listening_ = on;
    pulse_ = 0;
    listen_.To(on ? 1.0f : 0.0f);
    text_.Set(on ? text::kListening : Label());
}

void KeyField::SetPartial(const std::wstring& text) {
    if (listening_) text_.Set(text.empty() ? text::kListening : text);
}

void KeyField::Activate() {
    if (onClick) onClick();
}

bool KeyField::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= text_.Tick(dt);
    moving |= listen_.Tick(dt);
    moving |= held_.Tick(dt);
    moving |= flash_.Tick(dt);
    moving |= dim_.Tick(dt);
    moving |= shake_.Tick(dt);
    if (listening_ && motion::Lively()) {
        pulse_ += dt;
        moving = true;
    }
    return moving;
}

void KeyField::Draw(Canvas& canvas) {
    Canvas::Group group(canvas, 1, shake_.Offset());
    DrawFocus(canvas, bounds, radius);

    KeyLook look;
    look.solid = motion::Lerp(0.35f, 1, dim_);
    look.hover = hover_ * (1 - listen_);
    look.press = std::max({float(press_), float(listen_), float(held_)});
    look.lit = std::max(float(held_), float(flash_));
    look.outline = std::max(float(listen_), name_.empty() && !optional ? 1.0f : 0.0f);
    const Rect face = DrawKey(canvas, bounds, radius, look);

    // En attente d'une touche, le contour respire.
    if (listen_ > 0.01f) {
        const float breath = 0.5f - 0.5f * std::cos(pulse_ * 4.6f);
        canvas.Stroke(face.Inflate(3), radius + 3, Colors().accent, 1.5f, listen_ * (0.12f + 0.33f * breath));
    }

    const Rect inside = {face.x + 8, face.y, face.w - 16, face.h};
    if (look.lit > kInkSwitch) {
        canvas.TextFit(Type::Key, Label(), inside, Colors().onAccent);
        return;
    }
    const float quiet = name_.empty() && optional && !listening_ ? 0.6f : 1;
    Canvas::Group ink(canvas, motion::Lerp(kDisabled, quiet, dim_));
    text_.Draw(canvas, Type::Key, inside, Align::Center);
}

// ---------------------------------------------------------------- choix entre quelques options

void Segmented::SetLabels(std::initializer_list<std::wstring> labels) {
    count_ = 0;
    for (const std::wstring& label : labels)
        if (count_ < kMaxOptions) labels_[count_++] = label;
}

void Segmented::Select(int index, bool animate) {
    if (!animate) {
        left_.Snap(float(index));
        right_.Snap(float(index + 1));
    } else if (index != selected_) {
        const bool toRight = float(index) > left_;
        left_.To(float(index), toRight ? 0.30f : 0.18f);
        right_.To(float(index + 1), toRight ? 0.18f : 0.30f);
    }
    selected_ = index;
}

void Segmented::Choose(int index) {
    if (index == selected_ || index < 0 || index >= count_) return;
    Select(index, true);
    if (onChange) onChange(selected_);
}

int Segmented::At(float x) const {
    return std::min(count_ - 1, std::max(0, int((x - bounds.x) / bounds.w * float(count_))));
}

void Segmented::PointerHover(float x, float) {
    for (int i = 0; i < count_; ++i) optionHover_[i].To(i == At(x) ? 1.0f : 0.0f);
}

void Segmented::PointerDown(float x, float) { pointed_ = At(x); }
void Segmented::PointerUp() { pointed_ = -1; }
void Segmented::Activate() { Choose(pointed_ >= 0 ? pointed_ : (selected_ + 1) % count_); }

bool Segmented::Adjust(WPARAM vk) {
    if (vk != VK_LEFT && vk != VK_RIGHT) return false;
    Choose(selected_ + (vk == VK_LEFT ? -1 : 1));
    return true;
}

bool Segmented::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= left_.Tick(dt);
    moving |= right_.Tick(dt);
    moving |= dim_.Tick(dt);
    for (motion::Spring& h : optionHover_) moving |= h.Tick(dt);
    return moving;
}

void Segmented::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    Canvas::Group group(canvas, motion::Lerp(kDisabled, 1, dim_));
    DrawFocus(canvas, bounds, kControlRadius);
    const Rect frame = canvas.Crisp(bounds);
    canvas.Fill(frame, kControlRadius, c.background);
    canvas.Stroke(frame, kControlRadius, c.border);

    const float inset = 3;
    const Rect inner = canvas.Crisp(bounds.Inflate(-inset));
    const auto stop = [&](int i) { return canvas.Snap(inner.x + inner.w * float(i) / float(count_)); };
    const auto edge = [&](float t) {  // 0 bord gauche, `count_` bord droit
        const int i = std::min(count_ - 1, std::max(0, int(t)));
        return motion::Lerp(stop(i), stop(i + 1), t - float(i));
    };
    const Rect pill = {edge(left_), inner.y, edge(right_) - edge(left_), inner.h};
    const float radius = kControlRadius - inset + 1;
    canvas.Shadow(pill, radius, 3, 1, 0.05f);
    canvas.Fill(pill, radius, c.pill);
    canvas.Stroke(pill, radius, Mix(c.border, c.text, 0.08f));

    const Type type = bounds.h < kSmallHeight ? Type::Caption : Type::Strong;
    for (int i = 0; i < count_; ++i) {
        // La légende suit la pastille : elle s'éclaire à mesure qu'elle est couverte.
        const float covered =
            motion::Clamp01(std::min(float(right_), float(i + 1)) - std::max(float(left_), float(i)));
        const float bright = std::max(covered, 0.6f * hover_ * optionHover_[i]);
        const Rect option = {stop(i) + 3, inner.y, stop(i + 1) - stop(i) - 6, inner.h};
        canvas.TextFit(type, labels_[i], option, Mix(c.secondary, c.text, bright));
    }
}

// ---------------------------------------------------------------- vitesse

void Slider::SetValue(int value, bool animate) {
    value_ = std::min(maximum, std::max(minimum, value));
    if (animate) position_.To(Position(value_), 0.2f);
    else position_.Snap(Position(value_));
}

void Slider::Change(int value, float seconds) {
    value = std::min(maximum, std::max(minimum, value));
    position_.To(Position(value), seconds);
    if (value == value_) return;
    value_ = value;
    if (onChange) onChange(value_);
}

void Slider::Follow(float x, bool glide) {
    const float t = motion::Clamp01((x - bounds.x) / bounds.w);
    // Un clic sur la piste fait glisser le curseur ; ensuite il suit la main.
    Change(minimum + int(std::lround(t * float(maximum - minimum))), glide ? 0.2f : 0.06f);
}

void Slider::PointerDown(float x, float) {
    const float center = bounds.x + position_ * bounds.w;
    const bool onThumb = std::fabs(x - center) <= 11;
    grab_ = onThumb ? center - x : 0;
    drag_.To(1);
    if (!onThumb) Follow(x, true);
}

void Slider::PointerMove(float x, float) { Follow(x + grab_, false); }
void Slider::PointerUp() { drag_.To(0); }
bool Slider::Wheel(float notches) {
    Change(value_ + int(std::lround(notches * 5)), 0.14f);
    return true;
}

bool Slider::Adjust(WPARAM vk) {
    switch (vk) {
        case VK_LEFT:
        case VK_DOWN: Change(value_ - 1, 0.08f); return true;
        case VK_RIGHT:
        case VK_UP: Change(value_ + 1, 0.08f); return true;
        case VK_NEXT: Change(value_ - 10, 0.14f); return true;
        case VK_PRIOR: Change(value_ + 10, 0.14f); return true;
        case VK_HOME: Change(minimum, 0.2f); return true;
        case VK_END: Change(maximum, 0.2f); return true;
        default: return false;
    }
}

bool Slider::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= position_.Tick(dt);
    moving |= drag_.Tick(dt);
    return moving;
}

void Slider::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect track = canvas.Crisp(Rect::Line(bounds.x, bounds.CenterY(), bounds.w, 4));
    const float x = track.x + position_ * track.w, y = track.CenterY();
    const float radius = 7 + 0.8f * hover_ + 0.4f * drag_;

    canvas.Fill(track, 2, c.border);
    canvas.Fill({track.x, track.y, x - track.x, track.h}, 2, c.accent);
    canvas.Circle(x, y, radius + 7 * std::max(float(drag_), 0.5f * hover_), c.accent, 0.14f);
    DrawFocus(canvas, {x - radius, y - radius, 2 * radius, 2 * radius}, radius);
    canvas.Circle(x, y, radius + 2, c.surface);  // détache le curseur de sa piste
    canvas.Circle(x, y, radius, c.accent);
}

// ---------------------------------------------------------------- interrupteur

void Switch::Set(bool on, bool animate) {
    on_ = on;
    if (animate) knob_.To(on ? 1.0f : 0.0f);
    else knob_.Snap(on ? 1.0f : 0.0f);
}

void Switch::Activate() {
    Set(!on_, true);
    if (onChange) onChange(on_);
}

bool Switch::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return knob_.Tick(dt) || base;
}

void Switch::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect body = canvas.Crisp(Rect::Line(bounds.Right() - 32, bounds.CenterY(), 32, 18));
    DrawFocus(canvas, body, 9);
    const uint32_t off = Mix(c.border, c.text, 0.06f + 0.08f * hover_);
    canvas.Fill(body, 9, Mix(off, c.accent, knob_));

    const float margin = canvas.Snap(2), size = body.h - 2 * margin;
    const float width = size + 3 * press_;  // le bouton s'étire sous le doigt
    const Rect knob = {body.x + margin + knob_ * (body.w - 2 * margin - width), body.y + margin, width, size};
    canvas.Shadow(knob, 7, 3, 1, 0.10f);
    canvas.Fill(knob, 7, 0xFFFFFF);
}

// ---------------------------------------------------------------- case à cocher

void Checkbox::Set(bool on, bool animate) {
    on_ = on;
    if (animate) check_.To(on ? 1.0f : 0.0f);
    else check_.Snap(on ? 1.0f : 0.0f);
}

void Checkbox::Activate() {
    Set(!on_, true);
    if (onChange) onChange(on_);
}

bool Checkbox::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return check_.Tick(dt) || base;
}

void Checkbox::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect box = canvas.Crisp(Rect::Line(bounds.x, bounds.CenterY(), 18, 18));
    const float t = motion::Clamp01(check_);
    DrawFocus(canvas, box, 4);
    canvas.Fill(box, 4, Mix(c.background, c.accent, t));
    canvas.Stroke(box, 4, Mix(Mix(c.border, c.text, 0.18f + 0.25f * hover_), c.accent, t));
    canvas.Draw(Icon::Check, box.Inflate(-2), c.onAccent, t, 0, 0.7f + 0.3f * t);
    canvas.Text(Type::Label, label, {box.Right() + 10, bounds.y, bounds.w - 28, bounds.h}, Align::Left, c.text);
}

// ---------------------------------------------------------------- petite option

void Chip::Set(bool on, bool animate) {
    on_ = on;
    if (animate) lit_.To(on ? 1.0f : 0.0f);
    else lit_.Snap(on ? 1.0f : 0.0f);
}

void Chip::Activate() {
    Set(!on_, true);
    if (onChange) onChange(on_);
}

bool Chip::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return lit_.Tick(dt) || base;
}

void Chip::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect r = canvas.Crisp(bounds);
    const float lit = motion::Clamp01(lit_);
    DrawFocus(canvas, r, kControlRadius);
    canvas.Fill(r, kControlRadius, Mix(c.background, c.key, lit));
    canvas.Fill(r, kControlRadius, c.text, 0.05f * hover_ + 0.05f * press_);
    canvas.Stroke(r, kControlRadius, Mix(c.border, c.accent, lit));
    canvas.TextFit(Type::Caption, label, {r.x + 6, r.y, r.w - 12, r.h},
                   Mix(c.secondary, c.text, std::max(lit, 0.6f * hover_)));
}

// ---------------------------------------------------------------- boutons

void Button::Set(const std::wstring& label, bool primary, bool enabled, bool animate) {
    enabled_ = enabled;
    const Ink ink = !enabled ? Ink::Secondary : primary ? Ink::OnAccent : Ink::Text;
    if (animate) {
        text_.Set(label, ink);
        primary_.To(primary && enabled ? 1.0f : 0.0f);
        available_.To(enabled ? 1.0f : 0.0f);
    } else {
        text_.Snap(label, ink);
        primary_.Snap(primary && enabled ? 1.0f : 0.0f);
        available_.Snap(enabled ? 1.0f : 0.0f);
    }
}

void Button::Activate() {
    if (onClick) onClick();
}

bool Button::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= text_.Tick(dt);
    moving |= primary_.Tick(dt);
    moving |= available_.Tick(dt);
    return moving;
}

void Button::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect r = canvas.Crisp(bounds);
    DrawFocus(canvas, r, kControlRadius);

    const uint32_t quiet = Mix(c.surface, c.key, available_);
    canvas.Fill(r, kControlRadius, Mix(quiet, c.accent, primary_));
    canvas.Stroke(r, kControlRadius, Mix(Mix(c.border, c.text, 0.08f * available_), c.accent, primary_));
    canvas.Fill(r, kControlRadius, Mix(c.text, 0xFFFFFF, primary_), 0.06f * hover_ + 0.06f * press_);

    const uint32_t ink = enabled_ ? Mix(c.text, c.onAccent, primary_) : c.secondary;
    text_.Draw(canvas, small ? Type::Caption : Type::Strong, r.Inflate(-3), Align::Center);

    if (!shortcut.empty() && enabled_) {
        const float width = std::max(24.0f, std::min(96.0f, canvas.Measure(Type::Caption, shortcut) + 12));
        const Rect key = canvas.Crisp(Rect::Line(r.Right() - width - 8, r.CenterY(), width, 18));
        canvas.Stroke(key, 4, ink, 1, 0.35f);
        canvas.TextFit(Type::Caption, shortcut, key.Inflate(-4), ink, 0.85f);
    }
}

void Picker::SetLabel(const std::wstring& label, bool animate) {
    if (animate) text_.Set(label);
    else text_.Snap(label);
}

void Picker::Activate() {
    if (onClick) onClick();
}

bool Picker::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= text_.Tick(dt);
    moving |= open_.Tick(dt);
    return moving;
}

void Picker::Draw(Canvas& canvas) {
    const float room = bounds.w - kIconSize - 14;
    const float width = std::min(room, canvas.Measure(Type::Label, text_.Text()));
    const Rect frame = {bounds.Right() - width - kIconSize - 14, bounds.y, width + kIconSize + 14, bounds.h};
    DrawFocus(canvas, frame, kControlRadius);
    Veil(canvas, frame, kControlRadius, hover_, press_);
    const uint32_t ink = Mix(Colors().secondary, Colors().text, std::max(float(hover_), float(open_)));
    text_.Draw(canvas, Type::Label, {frame.x + 8, frame.y, width, frame.h}, Align::Left);
    canvas.Draw(Icon::Chevron, Rect::Line(frame.Right() - kIconSize - 4, frame.CenterY() + 0.5f, kIconSize, kIconSize),
                ink, 1, next ? -90.0f : 180 * open_);
}

void TextLink::Activate() {
    if (onClick) onClick();
}

void TextLink::Draw(Canvas& canvas) {
    const uint32_t ink = Mix(Colors().secondary, Colors().text, hover_);
    const float width = canvas.Measure(Type::Caption, label);
    const float icon = lead != Icon::Count ? kIconSize + 4 : 0;
    const float x = align == Align::Right ? bounds.Right() - width - icon : bounds.x;
    DrawFocus(canvas, {x - 2, bounds.y + 2, icon + width + 4, bounds.h - 4}, 3);
    if (icon > 0) canvas.Draw(lead, Rect::Line(x, bounds.CenterY(), kIconSize, kIconSize), ink);
    canvas.Text(Type::Caption, label, {x + icon, bounds.y, width, bounds.h}, Align::Left, ink);
    canvas.Line(x + icon, bounds.CenterY() + 7, x + icon + width, bounds.CenterY() + 7, ink, 1, 0.35f + 0.5f * hover_);
}

// ---------------------------------------------------------------- barre de navigation

void BarButton::SetState(bool on, bool animate) {
    if (animate) state_.To(on ? 1.0f : 0.0f);
    else state_.Snap(on ? 1.0f : 0.0f);
}

void BarButton::Activate() {
    if (onClick) onClick();
}

bool BarButton::Tick(float dt) {
    bool moving = Widget::Tick(dt);
    moving |= state_.Tick(dt);
    moving |= dim_.Tick(dt);
    return moving;
}

void BarButton::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const bool close = kind == Kind::Close;
    Canvas::Group group(canvas, motion::Lerp(kDisabled, 1, dim_));
    DrawFocus(canvas, bounds.Inflate(-3), kControlRadius - 1);
    if (close) canvas.Fill(bounds, kControlRadius, c.accent, hover_);
    else Veil(canvas, bounds, kControlRadius, hover_, press_);
    if (close) canvas.Fill(bounds, kControlRadius, 0x000000, 0.12f * press_);

    const float x = bounds.CenterX(), y = bounds.CenterY();
    const uint32_t ink = close ? Mix(c.text, c.onAccent, hover_) : c.text;
    switch (kind) {
        case Kind::Menu: {
            // Les trois traits deviennent une croix quand le menu est ouvert.
            const float t = motion::Clamp01(state_), w = 6.5f, gap = 4 * (1 - t), tilt = 4.4f * t;
            const float half = motion::Lerp(w, 4.4f, t);
            canvas.Line(x - half, y - gap - tilt, x + half, y - gap + tilt, ink, 1.3f);
            canvas.Line(x - half, y + gap + tilt, x + half, y + gap - tilt, ink, 1.3f);
            canvas.Line(x - w, y, x + w, y, ink, 1.3f, 1 - motion::Clamp01(t * 2));
            break;
        }
        case Kind::Theme: {
            // L'icône montre le thème vers lequel on va : un soleil en mode sombre, une lune en clair.
            const float t = motion::Clamp01(state_);
            const float sun = 1 - t;
            canvas.Ring(x, y, 3 * (0.6f + 0.4f * sun), ink, 1.2f, sun);
            for (int i = 0; i < 8; ++i) {
                const float angle = (float(i) / 8 + 0.15f * t) * 6.2831853f;
                const float from = 4.9f - 1.2f * t, to = 6.6f - 2.4f * t;
                canvas.Line(x + from * std::cos(angle), y + from * std::sin(angle), x + to * std::cos(angle) + 0.001f,
                            y + to * std::sin(angle) + 0.001f, ink, 1.2f, sun);
            }
            canvas.Draw(Icon::Moon, {x - 7.5f, y - 7.5f, 15, 15}, ink, t, -50 * (1 - t), 0.7f + 0.3f * t);
            break;
        }
        case Kind::Minimize: canvas.Line(x - 4.5f, y, x + 4.5f, y, ink, 1.1f); break;
        case Kind::Close: {
            const float r = 4;
            canvas.Line(x - r, y - r, x + r, y + r, ink, 1.1f);
            canvas.Line(x - r, y + r, x + r, y - r, ink, 1.1f);
            break;
        }
    }
}

void MenuItem::Activate() {
    if (onClick) onClick();
}

bool MenuItem::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return mark_.Tick(dt) || base;
}

void MenuItem::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Stroke(bounds.Inflate(-1), kControlRadius - 1, c.text, 1.5f, focus_);
    Veil(canvas, bounds, kControlRadius, hover_, press_);
    const uint32_t ink = current_ ? c.text : Mix(c.secondary, c.text, hover_);
    const float alpha = available_ ? 1 : kDisabled;
    float x = bounds.x + 10;
    if (icon != Icon::Count) {
        canvas.Draw(icon, Rect::Line(x, bounds.CenterY(), kIconSize, kIconSize), ink, alpha);
        x += kIconSize + 10;
    }
    canvas.TextClip(current_ ? Type::Strong : Type::Label, label, {x, bounds.y, bounds.Right() - 22 - x, bounds.h}, ink,
                    alpha);
    canvas.Circle(bounds.Right() - 14, bounds.CenterY(), 2.5f * motion::Clamp01(mark_), c.accent, mark_);
}

// ---------------------------------------------------------------- champ de texte

void TextField::Edit(const std::wstring& text) {
    text_ = text.substr(0, limit);
    visible = true;
    anchor_ = 0;
    caret_ = text_.size();
    stops_.clear();
}

void TextField::Move(size_t caret, bool select) {
    caret_ = std::min(caret, text_.size());
    if (!select) anchor_ = caret_;
}

void TextField::Replace(const std::wstring& text) {
    std::wstring clean;
    for (wchar_t c : text)
        if (c >= 0x20 && c != 0x7F) clean += c;
    const size_t first = First();
    text_.erase(first, Last() - first);
    clean.resize(std::min(clean.size(), limit - std::min(limit, text_.size())));
    text_.insert(first, clean);
    Move(first + clean.size(), false);
}

void TextField::Insert(wchar_t c) {
    const HWND owner = GetActiveWindow();
    switch (c) {
        case 1:  // Ctrl + A
            anchor_ = 0;
            caret_ = text_.size();
            break;
        case 3:   // Ctrl + C
        case 24:  // Ctrl + X
            if (First() != Last()) sys::WriteClipboard(owner, text_.substr(First(), Last() - First()));
            if (c == 24) Replace(L"");
            break;
        case 22: Replace(sys::ReadClipboard(owner)); break;  // Ctrl + V
        default:
            if (c >= 0x20 && c != 0x7F) Replace(std::wstring(1, c));
    }
}

void TextField::Blur() {
    if (!visible) return;
    visible = false;
    if (onAccept) onAccept(text_);
}

bool TextField::Adjust(WPARAM vk) {
    const bool select = GetKeyState(VK_SHIFT) < 0;
    const bool selected = First() != Last();
    switch (vk) {
        case VK_LEFT: Move(selected && !select ? First() : caret_ - std::min<size_t>(1, caret_), select); return true;
        case VK_RIGHT: Move(selected && !select ? Last() : caret_ + 1, select); return true;
        case VK_HOME: Move(0, select); return true;
        case VK_END: Move(text_.size(), select); return true;
        case VK_BACK:
            if (!selected && caret_) --anchor_;
            Replace(L"");
            return true;
        case VK_DELETE:
            if (!selected && caret_ < text_.size()) ++anchor_;
            Replace(L"");
            return true;
        case VK_RETURN: Blur(); return true;
        case VK_ESCAPE:
            visible = false;
            if (onCancel) onCancel();
            return true;
        default: return false;
    }
}

size_t TextField::Nearest(float x) const {
    size_t best = 0;
    for (size_t i = 1; i < stops_.size(); ++i)
        if (std::fabs(stops_[i] - x) < std::fabs(stops_[best] - x)) best = i;
    return best;
}

void TextField::PointerDown(float x, float) { Move(Nearest(x), GetKeyState(VK_SHIFT) < 0); }
void TextField::PointerMove(float x, float) { Move(Nearest(x), true); }

void TextField::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect r = canvas.Crisp(bounds);
    canvas.Fill(r, 4, c.background);
    canvas.Stroke(r, 4, c.accent);
    const Rect inside = {r.x + 7, r.y, r.w - 14, r.h};
    stops_ = canvas.Stops(Type::Label, text_);
    for (float& stop : stops_) stop += inside.x;
    const auto at = [&](size_t i) { return i < stops_.size() ? stops_[i] : inside.x; };
    if (First() != Last())
        canvas.Fill({at(First()), r.y + 4, at(Last()) - at(First()), r.h - 8}, 2, c.accent, 0.28f);
    canvas.Text(Type::Label, text_, inside, Align::Left, c.text);
    canvas.Line(at(caret_), r.y + 5, at(caret_), r.Bottom() - 5, c.accent, 1.2f);
}

// ---------------------------------------------------------------- défilement

void Scroller::Resize(float content) {
    content_ = content;
    bounds = {view.Right() - 12, view.y, 12, view.h};
    if (offset_.Target() > Overflow()) ScrollTo(Overflow(), 0.2f);
}

void Scroller::ScrollTo(float offset, float seconds) {
    offset_.To(std::min(Overflow(), std::max(0.0f, offset)), seconds);
}

void Scroller::Show(float top, float bottom) {
    if (bottom - offset_.Target() > view.h) ScrollTo(std::min(bottom - view.h, top), 0.24f);
    else if (top < offset_.Target()) ScrollTo(top, 0.24f);
}

Rect Scroller::Thumb() const {
    const float overflow = Overflow();
    const float height = std::max(24.0f, view.h * view.h / (view.h + overflow));
    const float y = overflow > 0 ? view.y + (view.h - height) * offset_ / overflow : view.y;
    return {view.Right() - 4, y, 4, height};
}

void Scroller::PointerDown(float x, float y) {
    const Rect thumb = Thumb();
    grab_ = y >= thumb.y && y < thumb.Bottom() ? y - thumb.y : thumb.h / 2;
    PointerMove(x, y);
}

void Scroller::PointerMove(float, float y) {
    const float room = view.h - Thumb().h;
    if (room > 0) ScrollTo((y - grab_ - view.y) / room * Overflow(), 0.05f);
}

bool Scroller::Wheel(float notches) {
    if (Overflow() <= 0) return false;
    ScrollTo(offset_.Target() - notches * 48, 0.16f);
    return true;
}

bool Scroller::Adjust(WPARAM vk) {
    if (Overflow() <= 0) return false;
    switch (vk) {
        case VK_UP: ScrollTo(offset_.Target() - 32, 0.12f); return true;
        case VK_DOWN: ScrollTo(offset_.Target() + 32, 0.12f); return true;
        case VK_PRIOR: ScrollTo(offset_.Target() - view.h + 16, 0.18f); return true;
        case VK_NEXT: ScrollTo(offset_.Target() + view.h - 16, 0.18f); return true;
        case VK_HOME: ScrollTo(0, 0.22f); return true;
        case VK_END: ScrollTo(Overflow(), 0.22f); return true;
        default: return false;
    }
}

bool Scroller::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return offset_.Tick(dt) || base;
}

void Scroller::Draw(Canvas& canvas) {
    if (Overflow() <= 0) return;
    const Palette& c = Colors();
    canvas.Fill({view.Right() - 4, view.y, 4, view.h}, 2, c.border, 0.6f);
    canvas.Fill(Thumb(), 2, Mix(c.secondary, c.text, hover_), 0.45f + 0.35f * std::max(float(hover_), float(focus_)));
}

// ---------------------------------------------------------------- texte long

void ScrollText::SetText(const std::wstring& text) {
    lines_.clear();
    size_t at = 0;
    while (at <= text.size()) {
        size_t end = text.find(L'\n', at);
        if (end == std::wstring::npos) end = text.size();
        size_t length = end - at;
        if (length && text[end - 1] == L'\r') --length;
        lines_.push_back(text.substr(at, length));
        at = end + 1;
    }
    scroll.Resize(float(lines_.size()) * Canvas::LineHeight(Type::Small));
}

void ScrollText::Draw(Canvas& canvas) const {
    const Palette& c = Colors();
    const Rect& view = scroll.view;
    // Seules les lignes visibles sont mises en page.
    const float line = Canvas::LineHeight(Type::Small), offset = scroll.Offset();
    const int first = std::max(0, int(offset / line));
    const int last = std::min(int(lines_.size()), first + int(view.h / line) + 2);
    canvas.PushClip(view);
    for (int i = first; i < last; ++i) {
        const std::wstring& text = lines_[size_t(i)];
        const Rect row = {view.x, canvas.Snap(view.y + float(i) * line - offset), view.w - 16, line};
        if (text.compare(0, 2, L"# ") == 0) canvas.Text(Type::Strong, text.substr(2), row, Align::Left, c.text);
        else canvas.Text(Type::Small, text, row, Align::Left, c.secondary);
    }
    canvas.PopClip();
}
