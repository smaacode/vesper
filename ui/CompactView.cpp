#include "ui/CompactView.h"

#include "ui/Strings.h"

using namespace theme;

namespace {

constexpr float kLeft = kMargin;
constexpr float kRight = kCompactWidth - kMargin;
constexpr float kRowStatus = kBarHeight + 27;
constexpr float kRowKeys = kBarHeight + 68;

constexpr float kCap = 32;
constexpr float kGap = 5;
constexpr float kField = 104;
constexpr float kFirstCap = kLeft + kField + 12;
constexpr float kLastCap = kFirstCap + float(config::kMoves) * (kCap + kGap) - kGap;  // son bord droit
constexpr float kDirection = 26;

}  // namespace

CompactView::CompactView() {
    strafe_.field.bounds = Rect::Line(kLeft, kRowKeys, kField, kCap);
    strafe_.field.radius = kControlRadius;
    strafe_.field.onClick = [this] { on.capture(Action::Strafe); };
    strafe_.SetNote(text::kStrafe, Ink::Secondary);
    for (int i = 0; i < config::kMoves; ++i)
        sequence_.Place(i, Rect::Line(kFirstCap + float(i) * (kCap + kGap), kRowKeys, kCap, kCap));
    sequence_.gap = kGap;
    sequence_.onChange = [this](int move) { on.first(move); };

    // Entre les touches et la vitesse, il n'y a de place que pour l'icône.
    direction_.bounds = Rect::Line(kLastCap, kRowKeys, kDirection, kCap);
    direction_.framed = false;
    direction_.onChange = [this](bool reversed) { on.direction(reversed); };

    arm_.onChange = [this](bool on_) { on.armed(on_); };
    profile_.next = true;
    profile_.onClick = [this] { on.profile((active_ + 1) % count_); };
    // Le bouton de sens touche la dernière touche : placé après elles, il garde son bord.
    widgets_ = {&strafe_.field, &sequence_, &direction_, &profile_, &arm_};
}

void CompactView::Localize() { strafe_.Localize(); }

void CompactView::Load(const Settings& settings, bool animate) {
    const Profile& profile = settings.Current();
    active_ = settings.active;
    count_ = settings.profiles.size();
    delay_ = profile.delayMs;
    profile_.SetLabel(NameOf(profile), animate);
    profile_.visible = count_ > 1;
    strafe_.SetName(profile.strafe, animate);
    for (int i = 0; i < config::kMoves; ++i) sequence_.SetLabel(i, key::Cap(profile.moves[size_t(i)]));
    sequence_.Select(profile.first, profile.reversed, animate);
    direction_.Load(profile, animate);
    arm_.visible = profile.mode == Mode::Toggle && !profile.strafe.Empty();
    live_.hasTrigger = !profile.strafe.Empty();
    status_.Set(live_, animate);

    // L'interrupteur n'existe qu'en mode Toggle ; le nom du profil prend sa place sinon.
    arm_.bounds = Rect::Line(kRight - 40, kRowStatus, 40, 26);
}

void CompactView::SetLive(const Live& live) {
    if (!live.SameState(live_)) status_.Set(live, true);
    if (live.armed != arm_.On()) arm_.Set(live.armed, true);
    live_ = live;
    strafe_.field.SetHeld(live.held && live.armed);
    sequence_.SetLive(live.running ? live.step : -1, live.armed);
}

bool CompactView::Tick(float dt) {
    bool moving = View::Tick(dt);
    moving |= strafe_.Tick(dt);
    moving |= status_.Tick(dt);
    return moving;
}

void CompactView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const float end = arm_.visible ? arm_.bounds.x : kRight + 8;
    if (strafe_.Busy()) {
        strafe_.note.Draw(canvas, Type::Label, Rect::Line(kLeft, kRowStatus, kRight - kLeft, 20), Align::Left);
    } else {
        status_.Draw(canvas, Rect::Line(kLeft, kRowStatus, end - kLeft, 20));
        const float start = kLeft + status_.Width(canvas) + 10;
        profile_.bounds = Rect::Line(start, kRowStatus, end - start, 26);
        if (profile_.visible) profile_.Draw(canvas);
        if (arm_.visible) arm_.Draw(canvas);
    }
    strafe_.field.Draw(canvas);
    sequence_.Draw(canvas);
    direction_.Draw(canvas);

    // La vitesse réglée et, pendant la macro, celle qui est mesurée.
    wchar_t delay[16];
    wsprintfW(delay, L"%d %s", delay_, text::kMilliseconds.Get());
    const std::wstring rate = live_.running ? Rate(live_.average) : std::wstring();
    const Rect right = {kLeft + kField, kRowKeys - 17, kRight - kLeft - kField, 18};
    canvas.Text(Type::Strong, delay, right, Align::Right, c.text);
    canvas.Text(Type::Caption, rate.empty() ? std::wstring(text::kSpeed) : rate, right.Offset(0, 17), Align::Right,
                c.secondary);
}
