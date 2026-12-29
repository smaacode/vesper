#include "ui/Popup.h"

#include <algorithm>

using namespace theme;

namespace {

constexpr float kEdge = 5;

}  // namespace

void Popup::Set(const std::vector<Entry>& entries, int columns, float itemWidth, float itemHeight) {
    count_ = std::min(kMax, int(entries.size()));
    columns_ = std::max(1, columns);
    width_ = itemWidth;
    height_ = itemHeight;
    bool found = false;
    for (int i = 0; i < count_; ++i) {
        const Entry& entry = entries[size_t(i)];
        items_[i].label = entry.label;
        items_[i].icon = entry.icon;
        items_[i].SetCurrent(entry.current, false);
        items_[i].SetAvailable(entry.enabled);
        items_[i].onClick = [this, i] {
            Close();
            if (onChoose) onChoose(i);
        };
        // Le menu s'ouvre sur son entrée courante ; s'il en marque plusieurs, sur la première.
        if (entry.current && !found) {
            pointed_ = i;
            found = true;
        }
    }
    if (pointed_ >= count_) pointed_ = 0;
}

Rect Popup::Size() const {
    const int rows = (count_ + columns_ - 1) / columns_;
    return {0, 0, float(columns_) * width_ + 2 * kEdge, float(rows) * height_ + 2 * kEdge};
}

// Les entrées se lisent de haut en bas, puis d'une colonne à l'autre.
void Popup::Place(float x, float y) {
    const int rows = (count_ + columns_ - 1) / columns_;
    frame_ = Size().Offset(x, y);
    for (int i = 0; i < count_; ++i) {
        const int column = i / rows, row = i % rows;
        items_[i].bounds = {x + kEdge + float(column) * width_, y + kEdge + float(row) * height_, width_, height_};
    }
}

void Popup::Open(float x, float y) {
    if (open_ || !count_) return;
    Place(x, y);
    open_ = true;
    shown_.To(1);
    if (onChange) onChange();
    if (onFocus) onFocus(&items_[pointed_]);
}

void Popup::Close() {
    if (!open_) return;
    open_ = false;
    shown_.To(0);
    if (onChange) onChange();
}

void Popup::AddTo(std::vector<Widget*>& widgets) {
    for (int i = 0; open_ && i < count_; ++i) widgets.push_back(&items_[i]);
}

bool Popup::Contains(const Widget* widget) const {
    for (const MenuItem& item : items_)
        if (widget == &item) return open_;
    return false;
}

void Popup::Move(int step) {
    for (int tries = 0; tries < count_; ++tries) {
        pointed_ = (pointed_ + step + count_) % count_;
        if (items_[pointed_].Enabled()) break;
    }
    if (onFocus) onFocus(&items_[pointed_]);
}

bool Popup::Key(WPARAM vk) {
    if (!open_) return false;
    const int rows = (count_ + columns_ - 1) / columns_;
    switch (vk) {
        case VK_ESCAPE: Close(); return true;
        case VK_UP: Move(-1); return true;
        case VK_DOWN: Move(1); return true;
        case VK_LEFT:
            if (columns_ > 1) Move(-rows);
            return true;
        case VK_RIGHT:
            if (columns_ > 1) Move(rows);
            return true;
        default: return false;
    }
}

bool Popup::Tick(float dt) {
    bool moving = shown_.Tick(dt);
    for (int i = 0; i < count_; ++i) moving |= items_[i].Tick(dt);
    return moving;
}

void Popup::Draw(Canvas& canvas) {
    const float shown = motion::Clamp01(shown_);
    if (shown <= 0.01f) return;
    const Palette& c = Colors();
    Canvas::Group group(canvas, shown, 0, -5 * (1 - shown));
    canvas.Shadow(frame_, kPanelRadius, 14, 5, 0.12f);
    canvas.Fill(frame_, kPanelRadius, c.surface);
    canvas.Stroke(frame_, kPanelRadius, Mix(c.border, c.text, 0.06f));
    for (int i = 0; i < count_; ++i) items_[i].Draw(canvas);
}
