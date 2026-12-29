#include "ui/DirectionButton.h"

#include "ui/Strings.h"

using namespace theme;

namespace {

constexpr float kSpin = 100;  // degrés parcourus pendant l'échange des deux flèches

}  // namespace

void DirectionButton::Load(const Profile& profile, bool animate) {
    reversed_ = profile.reversed;
    if (animate) turn_.To(reversed_ ? 1.0f : 0.0f);
    else turn_.Snap(reversed_ ? 1.0f : 0.0f);

    // Le sens change, pas la touche de départ.
    hint = text::kReverse;
    for (int i = 0, move = profile.first; i < config::kMoves; ++i, move = config::NextMove(move, !reversed_))
        hint += (i ? L", " : L"") + key::Cap(profile.moves[size_t(move)]);
}

// Le réglage revient par Load(), une fois appliqué : toutes les pages montrent donc le même sens.
void DirectionButton::Activate() {
    if (onChange) onChange(!reversed_);
}

bool DirectionButton::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return turn_.Tick(dt) || base;
}

void DirectionButton::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect r = canvas.Crisp(bounds);
    DrawFocus(canvas, r, kControlRadius);
    if (framed) {
        canvas.Fill(r, kControlRadius, c.key);
        canvas.Stroke(r, kControlRadius, Mix(c.border, c.text, 0.08f));
        canvas.Fill(r, kControlRadius, c.text, 0.06f * hover_ + 0.06f * press_);
    }

    // La flèche affichée part dans le nouveau sens pendant que l'autre arrive en tournant comme elle.
    const float t = motion::Clamp01(turn_), size = 1 - 0.08f * press_;
    const Rect box = {r.CenterX() - icon / 2, r.CenterY() - icon / 2, icon, icon};
    const uint32_t ink = framed ? c.text : Mix(c.secondary, c.text, hover_);
    canvas.Draw(Icon::TurnLeft, box, ink, 1 - t, kSpin * t, size);
    canvas.Draw(Icon::TurnRight, box, ink, t, -kSpin * (1 - t), size);
}
