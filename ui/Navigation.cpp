#include "ui/Navigation.h"

#include <algorithm>

#include "app/Identity.h"
#include "ui/Strings.h"

using namespace theme;

namespace {

// Boutons : l'icône est petite, la zone de clic occupe presque toute la hauteur de la barre.
constexpr float kButtonWidth = 36;
constexpr float kButtonHeight = 32;
constexpr float kEdge = 4;
constexpr float kMiddle = kBarHeight / 2;

constexpr float kLogoX = 50;
constexpr float kLogoWidth = 24;
constexpr float kNameX = kLogoX + kLogoWidth + 9;

constexpr float kMenuX = 8;
constexpr float kMenuY = kBarHeight + 5;
constexpr float kItemWidth = 168;
constexpr float kItemHeight = 32;

constexpr float kHintHeight = 24;

constexpr struct {
    Page page;
    Icon icon;
    text::Text label;
} kEntries[] = {
    {Page::Home, Icon::Home, text::kHome},
    {Page::Settings, Icon::Sliders, text::kSettings},
    {Page::Updates, Icon::History, text::kUpdates},
    {Page::Credits, Icon::Info, text::kCredits},
};

// Entrée du menu qui mène à une page, ou qui la contient.
Page EntryOf(Page page) {
    return page == Page::Licenses ? Page::Credits : page == Page::Confirm ? Page::Settings : page;
}

}  // namespace

Navigation::Navigation() {
    burger_.kind = BarButton::Kind::Menu;
    burger_.bounds = Rect::Line(kEdge, kMiddle, kButtonWidth, kButtonHeight);
    burger_.onClick = [this] {
        if (menu_.IsOpen()) menu_.Close();
        else OpenMenu();
    };
    close_.kind = BarButton::Kind::Close;
    close_.onClick = [this] { on.close(); };
    minimize_.kind = BarButton::Kind::Minimize;
    minimize_.onClick = [this] { on.minimize(); };
    theme_.kind = BarButton::Kind::Theme;
    theme_.onClick = [this] { on.theme(); };

    menu_.onChoose = [this](int index) { Go(kEntries[index].page); };
    menu_.onFocus = [this](Widget* widget) { Focus(widget); };
    menu_.onChange = [this] {
        burger_.SetState(menu_.IsOpen(), true);
        Arrange();
        if (!menu_.IsOpen()) Focus(&burger_);
    };
    Resize(kWidth, kHeight);
}

Rect Navigation::LogoBox() { return Rect::Line(kLogoX, kMiddle, kLogoWidth, kLogoWidth * Canvas::kLogoRatio); }

void Navigation::Add(Page page, View& view) {
    views_[int(page)] = &view;
    view.onArrange = [this] { Arrange(); };
    view.onFocus = [this](Widget* widget) { Focus(widget); };
}

void Navigation::SetHome(View& view, bool compact) {
    Add(Page::Home, view);
    compactHome_ = compact;
    if (page_ == Page::Home && pager_.Current()) {
        pager_.Show(&view, 1, false);
        Arrange();
    }
}

void Navigation::Resize(float width, float height) {
    width_ = width;
    height_ = height;
    int rank = 0;
    for (BarButton* button : {&close_, &minimize_, &theme_})
        button->bounds = Rect::Line(width - kEdge - float(++rank) * kButtonWidth, kMiddle, kButtonWidth, kButtonHeight);
}

void Navigation::Localize() {
    burger_.hint = text::kMenuHint;
    close_.hint = text::kClose;
    minimize_.hint = text::kMinimize;
    theme_.hint = light_ ? text::kToDark : text::kToLight;
    FillMenu();
    for (View* view : views_)
        if (view) view->Localize();
}

void Navigation::SetLight(bool light, bool animate) {
    light_ = light;
    theme_.SetState(light, animate);
    theme_.hint = light ? text::kToDark : text::kToLight;
}

// ---------------------------------------------------------------- pages

void Navigation::Go(Page page, bool animate) {
    View* next = views_[int(page)];
    if (!next || next == pager_.Current()) return;
    const float direction = int(page) >= int(page_) ? 1.0f : -1.0f;
    page_ = page;
    pager_.Show(next, direction, animate);

    // Rien d'autre n'est accessible avant d'avoir validé l'avertissement ou répondu à une question.
    burger_.SetAvailable(page != Page::Notice && page != Page::Confirm);
    FillMenu();
    Arrange();
    Focus(nullptr);
    if (on.opened) on.opened(page);
}

void Navigation::Arrange() {
    widgets_.clear();
    widgets_.push_back(&burger_);
    if (menu_.IsOpen()) menu_.AddTo(widgets_);
    else if (const View* view = pager_.Current())
        widgets_.insert(widgets_.end(), view->Widgets().begin(), view->Widgets().end());
    for (BarButton* button : {&theme_, &minimize_, &close_}) widgets_.push_back(button);
    Arranged();
}

// ---------------------------------------------------------------- menu

void Navigation::FillMenu() {
    std::vector<Popup::Entry> entries;
    for (const auto& entry : kEntries) entries.push_back({entry.label, entry.icon, entry.page == EntryOf(page_)});
    // Dans la petite fenêtre, quatre entrées l'une sous l'autre ne tiendraient pas.
    menu_.Set(entries, width_ < kWidth ? 2 : 1, kItemWidth, kItemHeight);
}

void Navigation::OpenMenu() {
    FillMenu();
    menu_.Open(kMenuX, kMenuY);
}

bool Navigation::Key(WPARAM vk) {
    if (menu_.IsOpen()) return menu_.Key(vk);
    return pager_.Current() && pager_.Current()->Key(vk);
}

bool Navigation::Wheel(float notches) {
    return !menu_.IsOpen() && pager_.Current() && pager_.Current()->Wheel(notches);
}

void Navigation::Pressed(Widget* widget) {
    hintShown_.Snap(0);
    hintAt_ = 0;
    if (!menu_.IsOpen()) {
        if (pager_.Current()) pager_.Current()->Pressed(widget);
    } else if (widget != &burger_ && !menu_.Contains(widget)) {
        menu_.Close();
    }
}

// ---------------------------------------------------------------- bulles d'aide

// Les boutons de la barre et certains de ceux des pages n'ont pas de texte : ce qu'ils font s'affiche si
// la souris s'y arrête.
void Navigation::UpdateHint() {
    const Widget* hovered = nullptr;
    for (const Widget* widget : widgets_)
        if (widget->Hovered() && !widget->hint.empty() && !menu_.IsOpen()) hovered = widget;

    const ULONGLONG now = GetTickCount64();
    // Un composant peut décrire plusieurs zones (les touches de la séquence) : après un clic, qui masque
    // la bulle, passer à une autre zone vaut un nouveau survol.
    const Rect about = hovered ? hovered->HintBox() : Rect{};
    const bool elsewhere = hovered && hovered == hinted_ && !hintAt_ && (about.x != hintBox_.x || about.y != hintBox_.y);
    hintBox_ = about;
    if (hovered != hinted_ || elsewhere) {
        const bool reading = hintShown_ > 0.5f;  // d'un bouton à l'autre, plus besoin d'attendre
        hinted_ = hovered;
        hintShown_.To(0);
        hintAt_ = hovered ? now + (reading ? 0 : ULONGLONG(motion::kHintDelay * 1000)) : 0;
        if (hovered && !reading && on.wake) on.wake(UINT(motion::kHintDelay * 1000) + 10);
    }
    if (hinted_ && hintAt_ && now >= hintAt_) hintShown_.To(1);
}

// ---------------------------------------------------------------- animation

bool Navigation::Tick(float dt) {
    bool moving = pager_.Tick(dt);
    for (BarButton* button : {&burger_, &theme_, &minimize_, &close_}) moving |= button->Tick(dt);
    moving |= menu_.Tick(dt);
    UpdateHint();
    moving |= hintShown_.Tick(dt);
    return moving;
}

// ---------------------------------------------------------------- dessin

void Navigation::DrawBar(Canvas& canvas) {
    const Palette& c = Colors();
    canvas.Line(0, kBarHeight, width_, kBarHeight, c.border);
    if (!logoHidden_) canvas.Logo(LogoBox(), 1, true);
    // Sans nom officiel, le logo seul identifie l'application (config/identite.cmake).
    if (identity::HasOfficialName())
        canvas.Text(Type::Strong, identity::kOfficialName, Rect::Line(kNameX, kMiddle, 120, 18), Align::Left, c.text);
    for (BarButton* button : {&burger_, &theme_, &minimize_, &close_}) button->Draw(canvas);
}

void Navigation::DrawHint(Canvas& canvas) {
    if (!hinted_ || hintShown_ <= 0.01f) return;
    const Palette& c = Colors();
    const Rect about = hinted_->HintBox();
    const float width = canvas.Measure(Type::Caption, hinted_->hint) + 16;
    const float x = std::min(width_ - width - 6, std::max(6.0f, about.CenterX() - width / 2));
    // Sous la barre pour ses boutons ; dans une page, au-dessus du bouton, qui reste visible.
    const float y = about.y < kBarHeight ? kBarHeight + 5 : about.y - 5 - kHintHeight;
    const Rect box = canvas.Crisp({x, y, width, kHintHeight});
    Canvas::Group group(canvas, hintShown_);
    canvas.Shadow(box, 5, 8, 2, 0.10f);
    canvas.Fill(box, 5, c.surface);
    canvas.Stroke(box, 5, Mix(c.border, c.text, 0.06f));
    canvas.Text(Type::Caption, hinted_->hint, box, Align::Center, c.text);
}

void Navigation::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const bool framed = !(compactHome_ && page_ == Page::Home);
    const Rect panel = canvas.Crisp({kMargin, kPanelTop, kPanelWidth, kPanelHeight});
    if (framed) canvas.Fill(panel, kPanelRadius, c.surface);
    pager_.Draw(canvas);
    // Par-dessus les filets des pages, pour un contour toujours net.
    if (framed) canvas.Stroke(panel, kPanelRadius, c.border);
    DrawBar(canvas);
    if (pager_.Current()) pager_.Current()->DrawAbove(canvas);
    menu_.Draw(canvas);
    DrawHint(canvas);
}
