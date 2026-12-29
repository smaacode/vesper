#include "ui/settings/RemovalPage.h"

using namespace theme;

namespace {

constexpr float kChoice = 228;
constexpr float kRowExtent = kPanelTop + 30;
constexpr float kRowNote = kPanelTop + 66;
constexpr float kShelf = kPanelTop + 92;
constexpr float kRowReset = kPanelTop + 118;
constexpr float kRowResetNote = kPanelTop + 148;
constexpr float kRowButton = kPanelBottom - 30;

}  // namespace

RemovalPage::RemovalPage() {
    extent_.bounds = Rect::Line(kRight - kChoice, kRowExtent, kChoice, kFieldHeight);
    extent_.onChange = [this](int) { Refresh(true); };
    reset_.bounds = Rect::Line(kLeft, kRowReset, 200, 28);
    reset_.onChange = [this](bool) { Refresh(true); };
    remove_.bounds = Rect::Line(kRight - 148, kRowButton, 148, 32);
    remove_.onClick = [this] { onAsk(Chosen()); };
    widgets_ = {&extent_, &reset_, &remove_};
}

setup::Scope RemovalPage::Chosen() const {
    return reset_.On()               ? setup::Scope::Reset
           : extent_.Selected() == 1 ? setup::Scope::Complete
                                     : setup::Scope::Standard;
}

void RemovalPage::Refresh(bool animate) {
    const text::Text& note = extent_.Selected() == 1 ? text::kCompleteNote : text::kStandardNote;
    if (animate) note_.Set(note, Ink::Secondary);
    else note_.Snap(note, Ink::Secondary);
    // La remise à zéro ne retire pas l'application : l'étendue de la désinstallation n'a plus d'objet.
    extent_.SetAvailable(!reset_.On());
    remove_.Set(reset_.On() ? text::kResetAll : text::kUninstall, false, true, animate);
}

void RemovalPage::Localize() {
    extent_.SetLabels({text::kStandard, text::kComplete});
    reset_.label = text::kHardReset;
    Refresh(false);
}

void RemovalPage::Shown(bool visible) {
    if (!visible) return;
    reset_.Set(false, false);
    extent_.Select(0, false);
    Refresh(false);
}

bool RemovalPage::Tick(float dt) {
    const bool moving = View::Tick(dt);
    return note_.Tick(dt) || moving;
}

void RemovalPage::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    {
        Canvas::Group group(canvas, reset_.On() ? 0.45f : 1);
        canvas.Text(Type::Label, text::kRemoval, Rect::Line(kLeft, kRowExtent, 200, 18), Align::Left, c.text);
        note_.Draw(canvas, Type::Caption, Rect::Line(kLeft, kRowNote, kWidth, 34), Align::Left, true);
    }
    canvas.Line(kLeft, kShelf, kRight, kShelf, c.border);
    canvas.TextBlock(Type::Caption, text::kHardResetNote, Rect::Line(kLeft + 28, kRowResetNote, kWidth - 28, 34),
                     c.secondary);
    DrawAll(canvas, widgets_);
}
