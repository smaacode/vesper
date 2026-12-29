#include "ui/settings/KeysPage.h"

using namespace theme;

namespace {

constexpr float kField = 144;
constexpr float kMoveGap = 4;
constexpr float kMove = (kField - 3 * kMoveGap) / 4;
constexpr float kChoice = 216;

enum Line { kStrafeLine, kMovesLine, kToggleLine, kNextLine, kKillLine, kLegendsLine };

constexpr struct {
    Action action;
    int row;
    const text::Text& name;
    const text::Text& note;
} kShortcuts[] = {
    {Action::Strafe, kStrafeLine, text::kStrafe, text::kStrafeNote},
    {Action::Toggle, kToggleLine, text::kToggle, text::kToggleNote},
    {Action::Next, kNextLine, text::kNext, text::kNextNote},
    {Action::Kill, kKillLine, text::kKill, text::kKillNote},
};

}  // namespace

KeysPage::KeysPage() {
    const auto at = [this](Action action) -> ShortcutRow& { return shortcuts_[int(action)]; };
    for (const auto& s : kShortcuts) {
        ShortcutRow& row = at(s.action);
        row.field.bounds = AtRight(s.row, kField);
        row.SetNote(s.note, Ink::Secondary);
    }
    for (int i = 0; i < config::kMoves; ++i) {
        ShortcutRow& row = at(MoveAction(i));
        row.field.bounds =
            Rect::Line(kRight - kField + float(i) * (kMove + kMoveGap), Center(kMovesLine), kMove, kFieldHeight);
        row.SetNote(text::kMovesNote, Ink::Secondary);
    }
    for (int i = 0; i < kActions; ++i) {
        shortcuts_[i].field.radius = kControlRadius;
        shortcuts_[i].field.onClick = [this, i] { onCapture(Action(i)); };
    }

    at(Action::Next).field.optional = true;

    direction_.bounds = Rect::Line(kRight - kField - 12 - kFieldHeight, Center(kMovesLine), kFieldHeight, kFieldHeight);
    direction_.onChange = [this](bool reversed) {
        edit([reversed](Settings& s) { s.Current().reversed = reversed; });
    };

    clear_.align = Align::Right;
    clear_.bounds = Rect::Line(kRight - kField - 60, Center(kNextLine), 48, 22);
    clear_.onClick = [this] { edit([](Settings& s) { s.next = {}; }); };

    legends_.bounds = AtRight(kLegendsLine, kChoice);
    legends_.onChange = [this](int index) { edit([index](Settings& s) { s.legends = key::Legends(index); }); };

    widgets_ = {&at(Action::Strafe).field, &direction_,                &at(Action::Forward).field,
                &at(Action::Left).field,   &at(Action::Back).field,    &at(Action::Right).field,
                &at(Action::Toggle).field, &clear_,                    &at(Action::Next).field,
                &at(Action::Kill).field,   &legends_};
}

void KeysPage::Localize() {
    for (ShortcutRow& row : shortcuts_) row.Localize();
    clear_.label = text::kClear;
    legends_.SetLabels({text::kAutomatic, L"AZERTY", L"QWERTY"});
}

void KeysPage::Load(const Settings& settings, bool animate) {
    for (int i = 0; i < kActions; ++i) {
        const Action action = Action(i);
        if (IsMove(action)) {
            Row(action)->field.SetName(key::Cap(settings.For(action).key), animate);
            Row(action)->SetNote(settings.Current().reversed ? text::kMovesReversedNote : text::kMovesNote,
                                 Ink::Secondary, animate);
        } else {
            Row(action)->SetName(settings.For(action), animate);
        }
    }
    direction_.Load(settings.Current(), animate);
    Row(Action::Toggle)->field.SetAvailable(settings.Current().mode == Mode::Toggle);
    clear_.visible = !settings.next.Empty();
    legends_.Select(int(settings.legends), animate);
    const std::wstring detected = key::DetectedLayout();
    legendsNote_ = settings.legends == key::Legends::Windows && !detected.empty()
                       ? text::kLayoutDetected.Get() + detected
                       : std::wstring(text::kLayoutNote);
}

// Les quatre déplacements partagent une seule explication : celle de la touche en cours de saisie.
const ShortcutRow& KeysPage::MovesNote() const {
    for (int i = 0; i < config::kMoves; ++i)
        if (shortcuts_[int(MoveAction(i))].Busy()) return shortcuts_[int(MoveAction(i))];
    return shortcuts_[int(Action::Forward)];
}

bool KeysPage::Ambient() const {
    for (const ShortcutRow& row : shortcuts_)
        if (row.field.Listening()) return true;
    return false;
}

bool KeysPage::Tick(float dt) {
    bool moving = View::Tick(dt);
    for (ShortcutRow& row : shortcuts_) moving |= row.Tick(dt);
    return moving;
}

void KeysPage::Draw(Canvas& canvas) {
    DrawLines(canvas);
    for (const auto& s : kShortcuts) {
        // Le raccourci d'activation ne sert qu'en mode Toggle : sa ligne s'efface sinon.
        const ShortcutRow& row = *Row(s.action);
        Canvas::Group group(canvas, motion::Lerp(0.45f, 1, row.field.Dim()));
        DrawName(canvas, s.row, s.name);
        row.note.Draw(canvas, Type::Caption,
                      NoteBox(s.row, kField + (s.action == Action::Next && clear_.visible && !row.Busy() ? 52 : 0)),
                      Align::Left);
    }
    const ShortcutRow& moves = MovesNote();
    DrawName(canvas, kMovesLine, text::kMoves);
    moves.note.Draw(canvas, Type::Caption, NoteBox(kMovesLine, kField + (moves.Busy() ? 0 : kFieldHeight + 12)),
                    Align::Left);
    DrawName(canvas, kLegendsLine, text::kLayout);
    DrawNote(canvas, kLegendsLine, legendsNote_, kChoice);
    // L'explication d'une saisie ou d'un refus prend la place du petit bouton de sa ligne.
    const auto covered = [&](const Widget* w) {
        return (w == &clear_ && Row(Action::Next)->Busy()) || (w == &direction_ && moves.Busy());
    };
    for (Widget* w : widgets_)
        if (w->visible && !covered(w)) w->Draw(canvas);
}
