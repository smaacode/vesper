#include "ui/SettingsView.h"

#include <algorithm>

#include "ui/Strings.h"

using namespace theme;

namespace {

constexpr float kColumn = 140;
constexpr float kItemHeight = 30;
constexpr float kItemX = kMargin + 5;
constexpr float kItemWidth = kColumn - 10;

constexpr float kConfirmTime = 3;
constexpr float kMessageTime = 4;

const text::Text* const kNames[] = {&text::kProfiles, &text::kKeys,        &text::kKeyboard, &text::kInterface,
                                    &text::kAdvanced, &text::kDiagnostics, &text::kRemoval};

}  // namespace

SettingsView::SettingsView()
    : pages_{&profiles, &keys, &keyboard, &interface_, &advanced, &diagnostics, &removal} {
    const float top = kPanelTop + (kPanelHeight - kSections * kItemHeight) / 2;
    for (int i = 0; i < kSections; ++i) {
        items_[i].bounds = {kItemX, top + float(i) * kItemHeight, kItemWidth, kItemHeight};
        items_[i].onClick = [this, i] { Open(Section(i), true); };
        pages_[i]->onArrange = [this] { Arrange(); };
        pages_[i]->onFocus = [this](Widget* widget) { Focus(widget); };
    }
    restore_.align = Align::Right;
    restore_.bounds = Rect::Line(kPanelRight - 190, kFooter, 190, 24);
    restore_.onClick = [this] {
        if (confirmFor_ <= 0) {  // rien ne s'efface au premier clic
            confirmFor_ = kConfirmTime;
        } else {
            confirmFor_ = 0;
            onRestore(Page().Restorable().category);
        }
        UpdateRestore();
    };
}

// ---------------------------------------------------------------- sections

void SettingsView::Open(Section section, bool animate) {
    const float direction = section >= section_ ? 1.0f : -1.0f;
    const bool changed = section != section_ || !pager_.Current();
    section_ = section;
    for (int i = 0; i < kSections; ++i) items_[i].SetCurrent(i == int(section), animate);
    if (changed) pager_.Show(&Page(), direction, animate);
    confirmFor_ = messageFor_ = 0;
    UpdateRestore();
    UpdateFooter();
    Arrange();
    if (changed && onSection) onSection();
}

void SettingsView::Shown(bool visible) {
    // La section reste choisie quand on quitte les paramètres, mais elle n'est plus à l'écran.
    if (pager_.Current()) pager_.Current()->Shown(visible);
    confirmFor_ = messageFor_ = 0;
    UpdateRestore();
    UpdateFooter();
}

void SettingsView::Arrange() {
    widgets_.clear();
    for (MenuItem& item : items_) widgets_.push_back(&item);
    if (const View* page = pager_.Current())
        widgets_.insert(widgets_.end(), page->Widgets().begin(), page->Widgets().end());
    widgets_.push_back(&restore_);
    Arranged();
}

void SettingsView::Load(const Settings& settings, bool animate) {
    for (SettingsPage* page : pages_) page->Load(settings, animate);
}

void SettingsView::SetEdit(const std::function<void(const SettingsPage::Change&)>& edit) {
    for (SettingsPage* page : pages_) page->edit = edit;
}

void SettingsView::Localize() {
    for (int i = 0; i < kSections; ++i) {
        items_[i].label = *kNames[i];
        pages_[i]->Localize();
    }
    messageFor_ = 0;
    UpdateRestore();
    UpdateFooter();
}

// ---------------------------------------------------------------- bas de page

void SettingsView::UpdateRestore() {
    const text::Text* label = Page().Restorable().label;
    restore_.visible = label != nullptr;
    if (label) restore_.label = confirmFor_ > 0 ? text::kConfirm : *label;
}

void SettingsView::UpdateFooter() {
    if (messageFor_ > 0) footer_.Set(message_, Ink::Text);
    else if (!saved_) footer_.Set(text::kSaveFailed, Ink::Text);
    else footer_.Set(Page().Footer(), Ink::Secondary);
}

void SettingsView::SetSaved(bool saved) {
    saved_ = saved;
    UpdateFooter();
}

void SettingsView::Say(const std::wstring& message) {
    message_ = message;
    messageFor_ = kMessageTime;
    UpdateFooter();
}

// ---------------------------------------------------------------- clavier et souris

bool SettingsView::Key(WPARAM vk) {
    if (pager_.Current()->Key(vk)) return true;
    // Ctrl n'est pas nécessaire : Page préc. et suiv. passent d'une section à l'autre.
    const int step = vk == VK_PRIOR ? -1 : vk == VK_NEXT ? 1 : 0;
    const int next = int(section_) + step;
    if (!step || next < 0 || next >= kSections) return false;
    Open(Section(next), true);
    Focus(&items_[next]);
    return true;
}

void SettingsView::Pressed(Widget* widget) {
    pager_.Current()->Pressed(widget);
    if (widget != &restore_ && confirmFor_ > 0) {
        confirmFor_ = 0;
        UpdateRestore();
    }
}

// ---------------------------------------------------------------- animation et dessin

bool SettingsView::Tick(float dt) {
    bool moving = pager_.Tick(dt);
    for (MenuItem& item : items_) moving |= item.Tick(dt);
    moving |= restore_.Tick(dt);
    moving |= footer_.Tick(dt);
    if (confirmFor_ > 0) {
        confirmFor_ -= dt;
        if (confirmFor_ <= 0) UpdateRestore();
        moving = true;
    }
    if (messageFor_ > 0) {
        messageFor_ -= dt;
        if (messageFor_ <= 0) UpdateFooter();
        moving = true;
    }
    return moving;
}

void SettingsView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    for (MenuItem& item : items_) item.Draw(canvas);
    footer_.Draw(canvas, Type::Caption, Rect::Line(kMargin, kFooter, kPanelWidth - 200, 16), Align::Left);
    if (restore_.visible) restore_.Draw(canvas);
    canvas.Line(kMargin + kColumn, kPanelTop, kMargin + kColumn, kPanelBottom, c.border);
    pager_.Draw(canvas);
}
