#include "ui/ConfirmView.h"

using namespace theme;

namespace {

constexpr float kLeft = kMargin + kPadding;
constexpr float kRight = kPanelRight - kPadding;
constexpr float kRowTitle = kPanelTop + 29;
constexpr float kRowNote = kPanelTop + 52;
constexpr float kBar = 50;  // ligne des boutons
constexpr float kRowButtons = kPanelBottom - kBar / 2;

constexpr float kGroup = 22;
constexpr float kItem = 18;
constexpr float kBetween = 8;
constexpr float kDetails = kLeft + 218;  // colonne des emplacements

}  // namespace

ConfirmView::ConfirmView() {
    accept_.bounds = Rect::Line(kRight - 136, kRowButtons, 136, kControlHeight);
    cancel_.bounds = Rect::Line(kRight - 136 - 10 - 104, kRowButtons, 104, kControlHeight);
    // Une copie est appelée : l'action peut poser la question suivante, et remplacer celle-ci.
    accept_.onClick = [this] {
        const auto action = question_.onAccept;
        if (action) action();
    };
    cancel_.onClick = [this] {
        const auto action = question_.onCancel;
        if (action) action();
    };
    widgets_ = {&scroll_, &cancel_, &accept_};
}

void ConfirmView::Ask(Question question) {
    question_ = std::move(question);
    accept_.Set(question_.accept, true, true, false);
    cancel_.visible = !question_.cancel.empty();
    cancel_.Set(question_.cancel, false, true, false);

    const float top = question_.note.empty() ? kPanelTop + 48 : kPanelTop + 68;
    scroll_.view = {kLeft, top, kRight - kLeft + 12, kPanelBottom - kBar - 4 - top};
    float height = 0;
    for (const Question::Group& group : question_.groups) {
        if (height > 0) height += kBetween;
        height += kGroup + float(group.items.size()) * kItem;
    }
    scroll_.ToTop();
    scroll_.Resize(height);
}

bool ConfirmView::Key(WPARAM vk) {
    if (vk != VK_ESCAPE) return scroll_.Adjust(vk);
    (cancel_.visible ? cancel_ : accept_).Activate();
    return true;
}

void ConfirmView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Text(Type::Title, question_.title, Rect::Line(kLeft, kRowTitle, kRight - kLeft, 24), Align::Left, c.text);
    canvas.TextClip(Type::Caption, question_.note, Rect::Line(kLeft, kRowNote, kRight - kLeft, 16), c.secondary);

    canvas.PushClip(scroll_.view);
    float y = scroll_.view.y - scroll_.Offset();
    for (const Question::Group& group : question_.groups) {
        if (&group != &question_.groups.front()) y += kBetween;
        canvas.Text(Type::Strong, group.title, {kLeft, y, 300, kGroup}, Align::Left, c.text);
        y += kGroup;
        for (const Question::Item& item : group.items) {
            canvas.TextClip(Type::Caption, item.name,
                            {kLeft, y, (item.detail.empty() ? kRight : kDetails - 12) - kLeft, kItem},
                            Mix(c.secondary, c.text, 0.55f));
            canvas.TextClip(Type::Small, item.detail, {kDetails, y, kRight - 8 - kDetails, kItem}, c.secondary);
            y += kItem;
        }
    }
    canvas.PopClip();

    canvas.Line(kMargin, kPanelBottom - kBar, kPanelRight, kPanelBottom - kBar, c.border);
    DrawAll(canvas, widgets_);
    canvas.Text(Type::Caption, question_.footer, Rect::Line(kMargin, kFooter, kPanelWidth, 16), Align::Left,
                c.secondary);
}
