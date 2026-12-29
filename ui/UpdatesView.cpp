#include "ui/UpdatesView.h"

#include <algorithm>

#include "app/System.h"
#include "res/resource.h"
#include "ui/Strings.h"
#include "version.h"

using namespace theme;

namespace {

constexpr float kItem = 38;
constexpr float kLeft = kMargin + 22;
constexpr float kTexts = kLeft + 150;  // colonne des modifications
constexpr float kTextWidth = 452;
constexpr float kRight = kPanelRight - 22;

constexpr float kLine = 17;        // rubrique
constexpr float kBetween = 3;      // entre deux modifications
constexpr float kBetweenTopics = 9;
constexpr float kBelow = 14;

std::wstring Number(const history::Version& v) {
    wchar_t text[40];
    wsprintfW(text, L"%d.%d.%d", v.major, v.minor, v.patch);
    return text;
}

// Le fichier s'écrit avec l'apostrophe du clavier, l'interface avec celle des livres.
std::wstring Typeset(const std::string& utf8) {
    std::wstring text = sys::Widen(utf8);
    std::replace(text.begin(), text.end(), L'\'', L'’');
    return text;
}

// « 17 décembre 2026 », « 1er mars 2026 », « 17 December 2026 ».
std::wstring Written(const history::Date& d) {
    wchar_t text[48];
    const bool first = d.day == 1 && text::Current() == text::Language::French;
    wsprintfW(text, L"%d%s %s %d", d.day, first ? L"er" : L"", text::kMonths[d.month - 1].Get(), d.year);
    return text;
}

}  // namespace

// ---------------------------------------------------------------- une version

void UpdatesView::Row::Activate() {
    open_.To(Open() ? 0.0f : 1.0f);
    onToggle();
}

bool UpdatesView::Row::Tick(float dt) {
    const bool base = Widget::Tick(dt);
    return open_.Tick(dt) || base;
}

void UpdatesView::Row::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const float shown = motion::Clamp01(open_), y = bounds.CenterY();
    canvas.Fill(bounds, kControlRadius, c.text, 0.05f * hover_ + 0.04f * press_);
    canvas.Stroke(bounds.Inflate(-1), kControlRadius - 1, c.text, 1.5f, focus_);
    canvas.Text(Type::Strong, number, Rect::Line(kLeft, y, 90, 18), Align::Left, c.text);
    if (installed) {
        const float width = canvas.Measure(Type::Caption, text::kInstalledMark) + 16;
        const Rect mark = canvas.Crisp(Rect::Line(kTexts - 8, y, width, 20));
        canvas.Stroke(mark, 5, c.accent);
        canvas.Text(Type::Caption, text::kInstalledMark, mark, Align::Center, c.text);
    }
    canvas.Text(Type::Caption, date, Rect::Line(kRight - 26 - 200, y, 200, 16), Align::Right, c.secondary);
    canvas.Draw(Icon::Chevron, Rect::Line(kRight - 16, y, 16, 16),
                Mix(c.secondary, c.text, std::max(float(hover_), shown)), 1, 180 * shown);
}

// ---------------------------------------------------------------- page

UpdatesView::UpdatesView() {
    scroll_.view = {kMargin + 6, kPanelTop + 6, kPanelWidth - 12, kPanelHeight - 12};
    releases_ = history::Parse(sys::ResourceText(IDR_VERSIONS));
    history::Version current;
    history::Read(APP_VERSION_TEXT, current);
    for (size_t i = 0; i < releases_.size(); ++i) {
        rows_.push_back(std::make_unique<Row>());
        Row& row = *rows_.back();
        row.viewport = &scroll_.view;
        row.number = Number(releases_[i].version);
        row.installed = releases_[i].version == current;
        row.onToggle = [this, i] { Show(i); };
        row.onReveal = [this, i] { Show(i); };
        widgets_.push_back(&row);
    }
    widgets_.push_back(&scroll_);
}

void UpdatesView::Localize() {
    const bool english = text::Current() == text::Language::English;
    for (size_t i = 0; i < releases_.size(); ++i) {
        Row& row = *rows_[i];
        row.date = Written(releases_[i].date);
        row.notes.clear();
        for (int topic = 0; topic < int(history::Topic::Count); ++topic) {
            const auto& changes = releases_[i].changes[topic];
            if (changes.empty()) continue;
            row.notes.push_back({text::kTopics[topic], true});
            for (const history::Change& change : changes)
                row.notes.push_back({Typeset(english ? change.english : change.french)});
        }
    }
    measured_ = false;
}

void UpdatesView::Shown(bool visible) {
    if (visible) return;
    for (auto& row : rows_) row->Close();
    scroll_.ToTop();
    Place();
}

void UpdatesView::Measure(Canvas& canvas) {
    if (measured_) return;
    measured_ = true;
    for (auto& row : rows_) {
        float y = 4;
        for (size_t i = 0; i < row->notes.size(); ++i) {
            Note& note = row->notes[i];
            if (note.heading) {  // la première modification est sur la même ligne que sa rubrique
                if (i) y += kBetweenTopics;
                note.y = y;
            } else {
                note.y = y;
                y += canvas.Height(Type::Small, note.text, kTextWidth) + kBetween;
            }
        }
        row->height = y + kBelow;
    }
    Place();
}

void UpdatesView::Place() {
    float y = scroll_.view.y - scroll_.Offset(), total = 0;
    for (auto& row : rows_) {
        row->bounds = {scroll_.view.x, y, scroll_.view.w - 8, kItem};
        y += kItem + row->height * motion::Clamp01(row->Shown());
        total += kItem + (row->Open() ? row->height : 0);
    }
    scroll_.Resize(total);
}

void UpdatesView::Show(size_t index) {
    Place();
    float top = 0;
    for (size_t i = 0; i < index; ++i) top += kItem + (rows_[i]->Open() ? rows_[i]->height : 0);
    scroll_.Show(top, top + kItem + (rows_[index]->Open() ? rows_[index]->height : 0));
}

bool UpdatesView::Tick(float dt) {
    const bool moving = View::Tick(dt);
    Place();
    return moving;
}

// ---------------------------------------------------------------- dessin

void UpdatesView::DrawNotes(Canvas& canvas, const Row& row) const {
    const Palette& c = Colors();
    const float shown = motion::Clamp01(row.Shown());
    const Rect area = {scroll_.view.x, row.bounds.Bottom(), scroll_.view.w, row.height * shown};
    if (shown <= 0.01f || area.Bottom() < scroll_.view.y || area.y > scroll_.view.Bottom()) return;
    canvas.PushClip(area);
    Canvas::Group group(canvas, shown, 0, -8 * (1 - shown));
    const uint32_t ink = Mix(c.secondary, c.text, 0.55f);
    for (const Note& note : row.notes) {
        const float y = canvas.Snap(area.y + note.y);
        if (note.heading) {
            canvas.Text(Type::Caption, note.text, {kLeft, y - 0.5f, kTexts - kLeft - 16, kLine}, Align::Left, c.text);
        } else {
            canvas.Circle(kTexts, y + 8, 1.5f, c.secondary);
            canvas.Text(Type::Small, note.text, {kTexts + 10, y, kTextWidth, 200}, Align::Left, ink, 1, true);
        }
    }
    canvas.PopClip();
}

void UpdatesView::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    Measure(canvas);
    canvas.PushClip(scroll_.view);
    for (size_t i = 0; i < rows_.size(); ++i) {
        if (i) canvas.Line(kLeft, rows_[i]->bounds.y, kRight, rows_[i]->bounds.y, c.border);
        rows_[i]->Draw(canvas);
        DrawNotes(canvas, *rows_[i]);
    }
    canvas.PopClip();
    scroll_.Draw(canvas);
    canvas.Text(Type::Caption, text::kUpdatesFooter, Rect::Line(kMargin, kFooter, kPanelWidth, 16), Align::Left,
                c.secondary);
}
