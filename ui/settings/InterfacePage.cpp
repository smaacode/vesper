#include "ui/settings/InterfacePage.h"

using namespace theme;

namespace {

constexpr float kChoice = 228;
constexpr float kTrack = 168;
constexpr float kValue = 60;

enum Line { kThemeLine, kLanguageLine, kMotionLine, kSizeLine, kOpacityLine, kOnTopLine };

}  // namespace

InterfacePage::InterfacePage() {
    theme_.bounds = AtRight(kThemeLine, kChoice);
    theme_.onChange = [this](int index) { edit([index](Settings& s) { s.theme = ThemeChoice(index); }); };
    language_.bounds = AtRight(kLanguageLine, kChoice);
    language_.onChange = [this](int index) { edit([index](Settings& s) { s.language = LanguageChoice(index); }); };
    motion_.bounds = AtRight(kMotionLine, kChoice);
    motion_.onChange = [this](int index) { edit([index](Settings& s) { s.motion = MotionChoice(index); }); };
    size_.bounds = AtRight(kSizeLine, kChoice);
    size_.onChange = [this](int index) { edit([index](Settings& s) { s.compact = index == 1; }); };

    opacity_.bounds = Rect::Line(kRight - kValue - kTrack, Center(kOpacityLine), kTrack, 24);
    opacity_.minimum = config::kOpacityMin;
    opacity_.maximum = config::kOpacityMax;
    opacity_.onChange = [this](int value) { edit([value](Settings& s) { s.opacity = value; }); };
    onTop_.bounds = WholeRow(kOnTopLine);
    onTop_.onChange = [this](bool on) { edit([on](Settings& s) { s.onTop = on; }); };

    widgets_ = {&theme_, &language_, &motion_, &size_, &opacity_, &onTop_};
}

void InterfacePage::Localize() {
    theme_.SetLabels({text::kAutomatic, text::kDarkTheme, text::kLightTheme});
    language_.SetLabels({text::kAutomatic, L"Français", L"English"});
    motion_.SetLabels({text::kMotionFull, text::kMotionReduced, text::kMotionNone});
    size_.SetLabels({text::kExtended, text::kCompact});
}

void InterfacePage::Load(const Settings& settings, bool animate) {
    theme_.Select(int(settings.theme), animate);
    language_.Select(int(settings.language), animate);
    motion_.Select(int(settings.motion), animate);
    size_.Select(settings.compact ? 1 : 0, animate);
    if (opacity_.Value() != settings.opacity) opacity_.SetValue(settings.opacity, animate);
    if (onTop_.On() != settings.onTop || !animate) onTop_.Set(settings.onTop, animate);
}

void InterfacePage::Draw(Canvas& canvas) {
    DrawLines(canvas);
    DrawName(canvas, kThemeLine, text::kTheme);
    DrawName(canvas, kLanguageLine, text::kLanguage);
    DrawName(canvas, kMotionLine, text::kMotion);
    if (motionBlocked_) DrawNote(canvas, kMotionLine, text::kMotionBySystem, kChoice);
    DrawName(canvas, kSizeLine, text::kSize);
    DrawName(canvas, kOpacityLine, text::kOpacity);
    DrawName(canvas, kOnTopLine, text::kOnTop);
    DrawNote(canvas, kOnTopLine, text::kOnTopNote, 40);

    wchar_t value[16];
    wsprintfW(value, L"%d %%", opacity_.Value());
    canvas.Text(Type::Label, value, AtRight(kOpacityLine, kValue - 14), Align::Right, Colors().text);
    DrawAll(canvas, widgets_);
}
