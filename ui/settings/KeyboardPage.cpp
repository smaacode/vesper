#include "ui/settings/KeyboardPage.h"

#include <algorithm>

#include "ui/ShortcutRow.h"
#include "ui/StatusLine.h"

using namespace theme;

namespace {

constexpr float kTop = kPanelTop + 10;
constexpr float kBottomRow = kPanelBottom - 22;
constexpr float kButton = 104;
constexpr float kRoleWidth = 158;
constexpr float kRoleHeight = 26;
constexpr float kRefusalTime = 2.6f;

// Rôles proposés, dans l'ordre du menu. Les deux colonnes séparent la macro des raccourcis.
constexpr Action kRoles[] = {Action::Strafe, Action::Forward, Action::Left, Action::Back,
                             Action::Right,  Action::Toggle,  Action::Next, Action::Kill};
constexpr int kRemove = -1;
constexpr int kStart = -2;  // n'est pas un rôle : la touche de déplacement par laquelle la macro commence

}  // namespace

KeyboardPage::KeyboardPage() {
    map_.Place({kLeft, kTop, kWidth, 0});
    map_.onPick = [this](uint16_t code) { OpenRoles(code); };
    map_.onPoint = [this] { Describe(); };

    test_.bounds = Rect::Line(kRight - kButton, kBottomRow, kButton, 28);
    test_.small = true;
    test_.onClick = [this] { on.test(!measure_.testing); };

    roles_.onFocus = [this](Widget* widget) { Focus(widget); };
    roles_.onChange = [this] {
        Arrange();
        if (!roles_.IsOpen()) Focus(&map_);
    };
    roles_.onChoose = [this](int index) {
        const int choice = choices_[size_t(index)];
        if (choice == kStart) {
            const int move = settings_.Current().MoveOf(edited_);
            if (move >= 0) edit([move](Settings& s) { s.Current().first = move; });
        } else if (choice != kRemove) {
            on.assign(Action(choice), edited_);
        } else {
            on.clear(settings_.Current().strafe.key == edited_ ? Action::Strafe : Action::Next);
        }
    };
    Arrange();
}

void KeyboardPage::Arrange() {
    widgets_.clear();
    if (roles_.IsOpen()) roles_.AddTo(widgets_);
    else widgets_ = {&map_, &test_};
    Arranged();
}

void KeyboardPage::SetSource(std::function<bool(uint16_t)> pressed, std::function<bool(uint16_t)> simulated) {
    map_.pressed = std::move(pressed);
    map_.simulated = std::move(simulated);
}

void KeyboardPage::Load(const Settings& settings, bool) {
    settings_ = settings;
    map_.Load(settings);
    Describe();
}

void KeyboardPage::Localize() {
    test_.Set(measure_.testing ? text::kStopTest : text::kTest, !measure_.testing, true, false);
    map_.Load(settings_);
    Describe();
}

void KeyboardPage::Shown(bool visible) {
    if (!visible) {
        roles_.Close();
        refusedFor_ = 0;
        on.test(false);
    }
    on.watch(visible);
}

void KeyboardPage::Pressed(Widget* widget) {
    if (!roles_.Contains(widget)) roles_.Close();
}

// ---------------------------------------------------------------- rôles

std::wstring KeyboardPage::RolesOf(uint16_t code) const {
    for (Action action : kRoles) {
        const Shortcut shortcut = settings_.For(action);
        if (shortcut.key != code) continue;
        // « F9 » peut faire partie d'une combinaison : elle est rappelée en entier.
        const bool starts = IsMove(action) && MoveIndex(action) == settings_.Current().first;
        return NameOf(action) + (shortcut.mods ? L" (" + shortcut.Name() + L")" : std::wstring()) +
               (starts ? std::wstring(text::kAlsoStartKey) : std::wstring());
    }
    return text::kNoRole;
}

void KeyboardPage::OpenRoles(uint16_t code) {
    if (key::Reserved(code)) {
        Refuse(text::kRefusedReserved);
        return;
    }
    edited_ = code;
    choices_.clear();
    std::vector<Popup::Entry> entries;
    const bool moved = settings_.Current().MoveOf(code) >= 0;
    for (Action action : kRoles) {
        const bool current = settings_.For(action).key == code;
        // Deux touches de déplacement peuvent échanger leurs places.
        const bool possible = settings_.Check(action, {code, 0}).Accepted() || (moved && IsMove(action));
        entries.push_back({NameOf(action), Icon::Count, current, current || possible});
        choices_.push_back(int(action));
    }
    if (settings_.Current().strafe.key == code || settings_.next.key == code) {
        entries.push_back({text::kRemoveRole});
        choices_.push_back(kRemove);
    }
    if (moved) {  // la macro peut partir de n'importe laquelle de ses quatre touches
        const bool starts = settings_.Current().MoveOf(code) == settings_.Current().first;
        entries.push_back({text::kStartKey, Icon::Count, starts});
        choices_.push_back(kStart);
    }
    roles_.Set(entries, 2, kRoleWidth, kRoleHeight);

    const Rect size = roles_.Size(), key = map_.BoundsOf(code);
    const float x = std::min(kPanelRight - 8 - size.w, std::max(kLeft - 8, key.CenterX() - size.w / 2));
    const float below = key.Bottom() + 4;
    roles_.Open(x, below + size.h <= kHeight - 6 ? below : key.y - 4 - size.h);
}

void KeyboardPage::Refuse(const std::wstring& reason) {
    refusal_ = reason;
    refusedFor_ = kRefusalTime;
    Describe();
}

// ---------------------------------------------------------------- mesure

void KeyboardPage::SetMeasure(const Measure& measure) {
    if (measure.testing != measure_.testing)
        test_.Set(measure.testing ? text::kStopTest : text::kTest, !measure.testing, true, true);
    measure_ = measure;
    Describe();
}

void KeyboardPage::Describe() {
    const uint16_t pointed = map_.Pointed();
    if (refusedFor_ > 0) {
        status_.Set(refusal_, Ink::Text);
    } else if (measure_.running) {
        // Les chiffres changent souvent : ils se remplacent sans fondu.
        const std::wstring measured =
            !measure_.average ? std::wstring(text::kMeasuring)
                              : Rate(measure_.average) + L", " + text::kPlusMinus.Get() +
                                    Decimal(measure_.deviation / 1000.0) + L" " + text::kMilliseconds.Get() + L", " +
                                    (measure_.inOrder ? text::kInOrder : text::kOutOfOrder).Get();
        status_.Snap(measured, Ink::Text);
    } else if (pointed != key::kNone) {
        status_.Snap(key::Name(pointed) + text::kColon.Get() + RolesOf(pointed), Ink::Text);
    } else {
        status_.Set(text::kKeyboardHint, Ink::Secondary);
    }
}

bool KeyboardPage::Tick(float dt) {
    bool moving = map_.Tick(dt);
    moving |= test_.Tick(dt);
    moving |= roles_.Tick(dt);
    if (refusedFor_ > 0) {
        refusedFor_ -= dt;
        if (refusedFor_ <= 0) Describe();
        moving = true;
    } else if (!map_.Hovered()) {
        Describe();  // la souris a quitté le clavier
    }
    moving |= status_.Tick(dt);
    return moving;
}

void KeyboardPage::Draw(Canvas& canvas) {
    map_.Draw(canvas);
    test_.Draw(canvas);
    status_.Draw(canvas, Type::Caption, Rect::Line(kLeft, kBottomRow, kWidth - kButton - 16, 16), Align::Left);
}
