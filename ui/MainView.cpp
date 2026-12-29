#include "ui/MainView.h"

#include <algorithm>

#include "ui/Strings.h"

using namespace theme;

namespace {

// Une grille commune aux deux moitiés du panneau : les lignes de droite répondent à celles de gauche.
constexpr float kSplit = kMargin + kPanelWidth / 2;
constexpr float kShelf = kPanelTop + kPanelHeight / 2;  // à droite, sépare le mode de la vitesse

constexpr float kRowStatus = kPanelTop + 36;  // centres des lignes
constexpr float kRowUpper = kPanelTop + 89;
constexpr float kRowLower = kRowUpper + kKeySize + kKeyGap;
constexpr float kRowHint = kPanelTop + 192;

constexpr float kRowArm = kRowStatus + kControlHeight + 10;
constexpr float kRowSpeed = kRowLower;
constexpr float kRowTrack = kRowSpeed + 30;
constexpr float kRowMarks = kRowHint + 1;

constexpr float kLeft = kMargin + kPadding;
constexpr float kLeftEnd = kSplit - kPadding;
constexpr float kRight = kSplit + kPadding;
constexpr float kRightEnd = kPanelRight - kPadding;

constexpr float kUnit = kKeySize + kKeyGap;
constexpr float kHomeKey = kLeftEnd - 3 * kUnit + kKeyGap;  // bord gauche de la touche « gauche »
constexpr float kForwardKey = kHomeKey + 0.75f * kUnit;     // « avancer », décalée comme Z au-dessus de Q et S
constexpr float kDirection = 32;                            // bouton de sens, au-dessus de la touche « droite »

constexpr float kProfileItem = 158;

// Avancer en haut ; gauche, reculer et droite en dessous, comme sur le clavier et sur le logo.
Rect PlaceOf(int move) {
    return move == 0 ? Rect::Line(kForwardKey, kRowUpper, kKeySize, kKeySize)
                     : Rect::Line(kHomeKey + float(move - 1) * kUnit, kRowLower, kKeySize, kKeySize);
}

}  // namespace

MainView::MainView() {
    strafe_.field.bounds = Rect::Line(kLeft, kRowLower, kHomeKey - kKeyGap - kLeft, kKeySize);
    strafe_.field.onClick = [this] { on.capture(Action::Strafe); };
    strafe_.SetNote(text::kStrafe, Ink::Secondary);
    for (int i = 0; i < config::kMoves; ++i) sequence_.Place(i, PlaceOf(i));
    sequence_.bubble = false;  // au-dessus d'une touche du bas, une bulle cacherait celle du haut
    sequence_.onChange = [this](int move) { on.first(move); };

    direction_.bounds = Rect::Line(kLeftEnd - (kKeySize + kDirection) / 2, kRowUpper, kDirection, kDirection);
    direction_.icon = 18;
    direction_.onChange = [this](bool reversed) { on.direction(reversed); };

    profile_.bounds = Rect::Line(kLeftEnd - kProfileItem, kRowStatus, kProfileItem, 26);
    profile_.onClick = [this] { OpenProfiles(); };
    profiles_.onChange = [this] {
        profile_.SetOpen(profiles_.IsOpen());
        Arrange();
        if (!profiles_.IsOpen()) Focus(&profile_);
    };
    profiles_.onFocus = [this](Widget* widget) { Focus(widget); };
    profiles_.onChoose = [this](int index) {
        if (size_t(index) < names_.size()) on.profile(size_t(index));
        else on.manage();
    };

    mode_.bounds = Rect::Line(kRight, kRowStatus, kRightEnd - kRight, kControlHeight);
    mode_.onChange = [this](int index) { on.mode(index == 0 ? Mode::AlwaysOn : Mode::Toggle); };

    arm_.bounds = Rect::Line(kRight, kRowArm, kRightEnd - kRight, kControlHeight);
    arm_.onClick = [this] { on.armed(!live_.armed); };

    speed_.bounds = Rect::Line(kRight, kRowTrack, kRightEnd - kRight, 26);
    // La position va de lent à rapide : c'est l'opposé du délai.
    speed_.minimum = -config::kDelayMax;
    speed_.maximum = -config::kDelayMin;
    speed_.onChange = [this](int position) {
        SetDelay(-position, true);
        on.delay(delay_);
    };
    Arrange();
}

void MainView::Arrange() {
    widgets_.clear();
    if (profiles_.IsOpen()) profiles_.AddTo(widgets_);
    else widgets_ = {&strafe_.field, &sequence_, &direction_, &profile_, &mode_, &arm_, &speed_};
    Arranged();
}

// ---------------------------------------------------------------- profils

void MainView::OpenProfiles() {
    std::vector<Popup::Entry> entries;
    for (size_t i = 0; i < names_.size(); ++i) entries.push_back({names_[i], Icon::Count, i == active_});
    entries.push_back({text::kManageProfiles, Icon::Sliders});
    profiles_.Set(entries, entries.size() > 8 ? 2 : 1, kProfileItem, entries.size() > 8 ? 25 : 28);
    const Rect size = profiles_.Size();
    const float y = std::min(profile_.bounds.Bottom() + 2, kHeight - 6 - size.h);
    profiles_.Open(std::min(kLeftEnd + 8, kWidth - 8) - size.w, y);
}

void MainView::Pressed(Widget* widget) {
    if (!profiles_.Contains(widget)) profiles_.Close();
}

void MainView::Shown(bool visible) {
    if (!visible) profiles_.Close();
}

// ---------------------------------------------------------------- état

void MainView::Localize() {
    mode_.SetLabels({text::kAlwaysOn, text::kToggleMode});
    strafe_.Localize();
    Refresh(false);
}

void MainView::Load(const Settings& settings, bool animate) {
    const Profile& profile = settings.Current();
    names_.clear();
    for (const Profile& p : settings.profiles) names_.push_back(NameOf(p));
    active_ = settings.active;
    profile_.SetLabel(names_[active_], animate);

    strafe_.SetName(profile.strafe, animate);
    for (int i = 0; i < config::kMoves; ++i) sequence_.SetLabel(i, key::Cap(profile.moves[size_t(i)]));
    sequence_.Select(profile.first, profile.reversed, animate);
    direction_.Load(profile, animate);

    toggleMode_ = profile.mode == Mode::Toggle;
    mode_.Select(toggleMode_ ? 1 : 0, animate);
    arm_.shortcut = toggleMode_ ? settings.toggle.Name() : std::wstring();
    killName_ = settings.kill.Name();

    SetDelay(profile.delayMs, animate);
    if (speed_.Value() != -profile.delayMs) speed_.SetValue(-profile.delayMs, animate);
    live_.hasTrigger = !profile.strafe.Empty();
    Refresh(animate);
}

void MainView::SetDelay(int milliseconds, bool animate) {
    delay_ = milliseconds;
    const float warn = milliseconds < config::kDelayHumanLimit ? 1.0f : 0.0f;
    if (animate) tooFast_.To(warn);
    else tooFast_.Snap(warn);
}

void MainView::SetLive(const Live& live) {
    const bool listening = strafe_.field.Listening();
    const bool changed = !live.SameState(live_) || listening != listening_;
    live_ = live;
    listening_ = listening;
    strafe_.field.SetHeld(live.held && live.armed);
    sequence_.SetLive(live.running ? live.step : -1, live.armed);
    if (changed) Refresh(true);
}

void MainView::Refresh(bool animate) {
    // Sous le pointeur, une touche de la séquence : la ligne dit ce qu'un clic ferait, ou ce qu'elle est.
    const std::wstring hint = pointed_ < 0 || listening_ ? StatusLine::Hint(live_, listening_)
                              : pointed_ == sequence_.First()
                                  ? sequence_.Label(pointed_) + text::kHintStartKey.Get()
                                  : text::kHintStartWith.Get() + sequence_.Label(pointed_) + L".";
    const bool usable = toggleMode_ && live_.hasTrigger && !live_.locked;
    const std::wstring command = !toggleMode_ ? text::kAlwaysArmed : live_.armed ? text::kDisarm : text::kArm;
    status_.Set(live_, animate);
    if (animate) hint_.Set(hint, Ink::Secondary);
    else hint_.Snap(hint, Ink::Secondary);
    arm_.Set(command, !live_.armed, usable, animate);
}

// ---------------------------------------------------------------- animation

bool MainView::Tick(float dt) {
    bool moving = false;
    for (Widget* w :
         std::initializer_list<Widget*>{&strafe_.field, &sequence_, &direction_, &profile_, &mode_, &arm_, &speed_})
        moving |= w->Tick(dt);
    if (sequence_.Pointed() != pointed_) {
        pointed_ = sequence_.Pointed();
        Refresh(true);
    }
    moving |= profiles_.Tick(dt);
    moving |= strafe_.Tick(dt);
    moving |= status_.Tick(dt);
    moving |= hint_.Tick(dt);
    moving |= tooFast_.Tick(dt);
    return moving;
}

// ---------------------------------------------------------------- dessin

void MainView::DrawSpeed(Canvas& canvas) {
    const Palette& c = Colors();
    const Rect line = Rect::Line(kRight, kRowSpeed, kRightEnd - kRight, 30);
    canvas.Text(Type::Label, text::kSpeed, line, Align::Left, c.secondary);

    wchar_t delay[16];
    wsprintfW(delay, L"%d", delay_);
    const float unit = canvas.Measure(Type::Unit, text::kMilliseconds) + 5;
    canvas.Text(Type::Unit, text::kMilliseconds, line.Offset(0, 3), Align::Right, c.secondary);
    canvas.Text(Type::Number, delay, {line.x, line.y, line.w - unit, line.h}, Align::Right,
                Mix(c.text, c.accent, tooFast_));

    // Les repères laissent leur place à l'avertissement : rien ne bouge autour.
    const Rect marks = Rect::Line(kRight, kRowMarks, kRightEnd - kRight, 16);
    const float warn = motion::Clamp01(tooFast_);
    {
        Canvas::Group group(canvas, 1 - std::min(1.0f, warn * 1.8f));
        canvas.Text(Type::Caption, text::kSlow, marks, Align::Left, c.secondary);
        canvas.Text(Type::Caption, text::kFast, marks, Align::Right, c.secondary);
    }
    {
        Canvas::Group group(canvas, warn, 0, 4 * (1 - warn));
        canvas.Draw(Icon::Warning, Rect::Line(marks.x - 1, kRowMarks - 0.5f, 15, 15), c.accent);
        canvas.Text(Type::Caption, text::kTooFast, {marks.x + 19, marks.y, marks.w - 19, marks.h}, Align::Left, c.text);
    }
}

void MainView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Line(kSplit, kPanelTop, kSplit, kPanelBottom, c.border);
    canvas.Line(kSplit, kShelf, kPanelRight, kShelf, c.border);

    // La macro
    status_.Draw(canvas, Rect::Line(kLeft, kRowStatus, kLeftEnd - kLeft, 20));
    const float start = kLeft + status_.Width(canvas) + 10;  // le nom du profil prend la place qui reste
    profile_.bounds = Rect::Line(start, kRowStatus, kLeftEnd + 8 - start, 26);
    profile_.Draw(canvas);
    strafe_.note.Draw(canvas, Type::Label, Rect::Line(kLeft, kRowUpper, kForwardKey - 12 - kLeft, kKeySize),
                      Align::Left, true);
    strafe_.field.Draw(canvas);
    sequence_.Draw(canvas);
    direction_.Draw(canvas);

    // Pendant la macro, la cadence réellement mesurée.
    const Rect hint = Rect::Line(kLeft, kRowHint, kLeftEnd - kLeft, 16);
    const std::wstring rate = live_.running ? Rate(live_.average) : std::wstring();
    hint_.Draw(canvas, Type::Caption, hint, Align::Left);
    canvas.Text(Type::Caption, rate, hint, Align::Right, c.text);

    // Quand et à quelle vitesse
    mode_.Draw(canvas);
    arm_.Draw(canvas);
    DrawSpeed(canvas);
    speed_.Draw(canvas);

    // Ce qu'il faut savoir avant de jouer : le règlement, et comment tout arrêter.
    const Rect footer = Rect::Line(kMargin, kFooter, kPanelWidth, 16);
    const float kill = canvas.Measure(Type::Caption, killName_) + 5;
    const float reminder = canvas.Measure(Type::Caption, text::kKillReminder);
    canvas.Text(Type::Caption, killName_, footer, Align::Right, c.text);
    canvas.Text(Type::Caption, text::kKillReminder, {footer.x, footer.y, footer.w - kill, footer.h}, Align::Right,
                c.secondary);
    // Un raccourci à plusieurs touches prend de la place : le rappel du règlement s'arrête avant lui.
    canvas.Draw(Icon::Warning, Rect::Line(footer.x, kFooter - 0.5f, 15, 15), c.secondary);
    canvas.TextClip(Type::Caption, text::kRules,
                    {footer.x + 21, footer.y, footer.w - 21 - kill - reminder - 14, footer.h}, c.secondary);
}
