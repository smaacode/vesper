#include "ui/NoticeView.h"

#include "ui/Strings.h"

using namespace theme;

namespace {

constexpr float kLeft = kMargin + 64;
constexpr float kRight = kPanelRight - 32;
constexpr float kActions = kPanelBottom - 38;  // centre de la ligne de boutons
constexpr Rect kLead = {kLeft, kPanelTop + 30, 480, 46};
constexpr Rect kBody = {kLeft, kPanelTop + 90, 470, 60};

}  // namespace

NoticeView::NoticeView() {
    hide_.bounds = Rect::Line(kLeft, kActions, 270, 30);

    accept_.bounds = Rect::Line(kRight - 128, kActions, 128, kControlHeight);
    accept_.onClick = [this] { onAccept(hide_.On()); };

    widgets_ = {&accept_, &hide_};
}

void NoticeView::Localize() {
    hide_.label = text::kNoticeHide;
    accept_.Set(text::kNoticeAccept, true, true, false);
}

void NoticeView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Draw(Icon::Warning, {kMargin + 26, kPanelTop + 30, 22, 22}, c.accent);
    canvas.Text(Type::Title, text::kNoticeLead, kLead, Align::Left, c.text, 1, true);
    canvas.Text(Type::Body, text::kNoticeBody, kBody, Align::Left, c.secondary, 1, true);
    canvas.Text(Type::Caption, text::kNoticeWaiting, Rect::Line(kMargin, kFooter, kPanelWidth, 16), Align::Left,
                c.secondary);
    DrawAll(canvas, widgets_);
}
