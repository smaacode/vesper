#include "ui/settings/ProfilesPage.h"

#include "ui/ShortcutRow.h"

using namespace theme;

namespace {

constexpr float kItem = 32;
constexpr float kToolbar = 46;
constexpr float kListTop = kPanelTop + 6;
constexpr float kListHeight = kPanelHeight - kToolbar - 9;
constexpr float kGap = 5;

std::wstring Describe(const Profile& p) {
    wchar_t delay[16];
    wsprintfW(delay, L"%d %s", p.delayMs, text::kMilliseconds.Get());
    return (p.strafe.Empty() ? std::wstring(text::kNoKey) : p.strafe.Name()) + L", " + delay + L", " +
           (p.mode == Mode::Toggle ? text::kToggleMode : text::kAlwaysOn).Get() +
           (p.reversed ? std::wstring(L", ") + text::kReversed.Get() : std::wstring()) +
           // La touche de départ n'est dite que si ce n'est pas la première.
           (p.first ? L", " + (text::kStartsFrom.Get() + key::Cap(p.moves[size_t(p.first)])) : std::wstring());
}

}  // namespace

// ---------------------------------------------------------------- une ligne

void ProfilesPage::Row::SetCurrent(bool on, bool animate) {
    current_ = on;
    if (animate) mark_.To(on ? 1.0f : 0.0f);
    else mark_.Snap(on ? 1.0f : 0.0f);
}

bool ProfilesPage::Row::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return mark_.Tick(dt) || base;
}

void ProfilesPage::Row::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Fill(bounds, kControlRadius, c.text, 0.06f * hover_ + 0.05f * press_);
    canvas.Stroke(bounds.Inflate(-1), kControlRadius - 1, c.text, 1.5f, focus_);
    const float x = bounds.x + 10, y = bounds.CenterY();
    canvas.Ring(x, y, 4, Mix(c.border, c.text, 0.25f), 1.2f, 1 - mark_);
    canvas.Circle(x, y, 4 * motion::Clamp01(mark_), c.accent, mark_);
    if (!renaming)
        canvas.TextClip(current_ ? Type::Strong : Type::Label, name, {bounds.x + 25, bounds.y, 190, bounds.h},
                        Mix(Mix(c.secondary, c.text, 0.6f), c.text, std::max(float(mark_), float(hover_))));
    const Rect right = {bounds.x + 226, bounds.y, bounds.w - 232, bounds.h};
    canvas.Text(Type::Caption, detail, right, Align::Right, c.secondary);
}

// ---------------------------------------------------------------- page

ProfilesPage::ProfilesPage() {
    scroll_.view = {kLeft - 8, kListTop, kWidth + 16, kListHeight};
    for (size_t i = 0; i < config::kMaxProfiles; ++i) {
        rows_[i].viewport = &scroll_.view;
        rows_[i].onClick = [this, i] { on.select(i); };
        rows_[i].onReveal = [this, i] { scroll_.Show(float(i) * kItem, float(i + 1) * kItem); };
    }

    name_.visible = false;
    name_.viewport = &scroll_.view;
    name_.limit = config::kMaxNameLength;
    name_.onAccept = [this](const std::wstring& name) {
        EndRename();
        on.rename(name);
    };
    name_.onCancel = [this] { EndRename(); };

    const float width = (kWidth - (kCommands - 1) * kGap) / kCommands;
    const std::function<void()> actions[] = {[this] { on.create(); }, [this] { Rename(); },  [this] { on.duplicate(); },
                                             [this] { on.import(); }, [this] { on.save(); }, [this] { on.remove(); }};
    for (int i = 0; i < kCommands; ++i) {
        commands_[i].bounds = Rect::Line(kLeft + float(i) * (width + kGap), kPanelBottom - kToolbar / 2, width, 28);
        commands_[i].small = true;
        commands_[i].onClick = actions[i];
    }
}

void ProfilesPage::Localize() {
    const text::Text* labels[] = {&text::kNew,    &text::kRename, &text::kDuplicate,
                                  &text::kImport, &text::kExport, &text::kDelete};
    for (int i = 0; i < kCommands; ++i) commands_[i].Set(*labels[i], false, commands_[i].Enabled(), false);
}

void ProfilesPage::Load(const Settings& settings, bool animate) {
    count_ = settings.profiles.size();
    const bool moved = active_ != settings.active;
    active_ = settings.active;
    for (size_t i = 0; i < config::kMaxProfiles; ++i) {
        Row& row = rows_[i];
        row.visible = i < count_;
        if (!row.visible) continue;
        const Profile& p = settings.profiles[i];
        row.name = NameOf(p);
        row.detail = Describe(p);
        row.SetCurrent(i == active_, animate);
    }
    scroll_.Resize(float(count_) * kItem);
    if (moved) scroll_.Show(float(active_) * kItem, float(active_ + 1) * kItem);
    commands_[kNew].Set(text::kNew, false, settings.CanAddProfile(), false);
    commands_[kDuplicate].Set(text::kDuplicate, false, settings.CanAddProfile(), false);
    commands_[kImport].Set(text::kImport, false, true, false);
    commands_[kDelete].Set(text::kDelete, false, count_ > 1, false);
    Arrange();
}

void ProfilesPage::Arrange() {
    Place();
    widgets_.clear();
    for (size_t i = 0; i < count_; ++i) widgets_.push_back(&rows_[i]);
    widgets_.push_back(&scroll_);
    if (name_.visible) widgets_.push_back(&name_);
    for (Button& b : commands_) widgets_.push_back(&b);
    Arranged();
}

void ProfilesPage::Place() {
    const float width = kWidth + 12 - (scroll_.Overflow() > 0 ? 8 : 0);  // la barre de défilement prend sa place
    const float top = scroll_.view.y - scroll_.Offset();
    for (size_t i = 0; i < count_; ++i) rows_[i].bounds = {kLeft - 6, top + float(i) * kItem, width, kItem};
    const Rect& row = rows_[active_].bounds;
    name_.bounds = Rect::Line(row.x + 18, row.CenterY(), 200, 24);
}

void ProfilesPage::Rename() {
    if (name_.visible) return;
    on.typing(true);
    scroll_.Show(float(active_) * kItem, float(active_ + 1) * kItem);
    name_.Edit(rows_[active_].name);
    rows_[active_].renaming = true;
    Arrange();
    Focus(&name_);
}

void ProfilesPage::EndRename() {
    name_.visible = false;
    for (Row& row : rows_) row.renaming = false;
    on.typing(false);
    Arrange();
    Focus(&rows_[active_]);
}

void ProfilesPage::Shown(bool visible) {
    if (!visible && name_.visible) name_.Blur();
}

bool ProfilesPage::Key(WPARAM vk) {
    // Haut et bas changent de profil, F2 le renomme, comme dans l'Explorateur.
    if (vk == VK_F2) Rename();
    else if (vk == VK_UP && active_ > 0) on.select(active_ - 1);
    else if (vk == VK_DOWN && active_ + 1 < count_) on.select(active_ + 1);
    else return false;
    return true;
}

bool ProfilesPage::Tick(float dt) {
    bool moving = false;
    for (size_t i = 0; i < count_; ++i) moving |= rows_[i].Tick(dt);
    for (Button& b : commands_) moving |= b.Tick(dt);
    moving |= scroll_.Tick(dt);
    Place();
    return moving;
}

void ProfilesPage::Draw(Canvas& canvas) {
    canvas.PushClip(scroll_.view);
    for (size_t i = 0; i < count_; ++i) rows_[i].Draw(canvas);
    if (name_.visible) name_.Draw(canvas);
    canvas.PopClip();
    scroll_.Draw(canvas);
    canvas.Line(kLeft, kPanelBottom - kToolbar, kRight, kPanelBottom - kToolbar, Colors().border);
    for (Button& b : commands_) b.Draw(canvas);
}
