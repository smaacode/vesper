#include "ui/StatusLine.h"

#include <cmath>

#include "ui/Strings.h"

using namespace theme;

void StatusLine::Set(const Live& live, bool animate) {
    const text::Text& status = !live.hasTrigger ? text::kNoTrigger
                               : live.locked    ? text::kLocked
                               : live.refused   ? text::kStopped
                               : live.running   ? text::kRunning
                               : live.armed     ? text::kActive
                                                : text::kInactive;
    if (animate) {
        text_.Set(status);
    } else {
        text_.Snap(status);
        dot_.Snap(live.armed ? 1.0f : 0.0f);
    }
    dot_.To(live.armed ? 1.0f : 0.0f);
    halo_.To(live.running ? 1.0f : 0.0f);
}

std::wstring StatusLine::Hint(const Live& live, bool listening) {
    return listening          ? text::kHintListening
           : !live.hasTrigger ? text::kHintChoose
           : live.locked      ? text::kHintLocked
           : live.refused     ? text::kHintStopped
           : live.running     ? text::kHintRunning
           : live.armed       ? text::kHintActive
                              : text::kHintInactive;
}

bool StatusLine::Tick(float dt) {
    bool moving = text_.Tick(dt);
    moving |= dot_.Tick(dt);
    moving |= halo_.Tick(dt);
    if (halo_.Target() > 0) {
        time_ += dt;
        moving = true;
    }
    return moving;
}

void StatusLine::Draw(Canvas& canvas, const Rect& line) const {
    const Palette& c = Colors();
    const float x = line.x + 4, y = line.CenterY();
    if (halo_ > 0.01f && motion::Lively()) {
        const float wave = time_ - std::floor(time_);
        canvas.Circle(x, y, 4 + 7 * wave, c.accent, 0.35f * (1 - wave) * halo_);
    }
    canvas.Circle(x, y, 4, Mix(Mix(c.border, c.text, 0.18f), c.accent, dot_));
    text_.Draw(canvas, Type::Strong, {line.x + kIndent, line.y, line.w - kIndent, line.h}, Align::Left);
}

std::wstring Decimal(double value) {
    const int tenths = int(std::lround(value * 10));
    wchar_t text[24];
    wsprintfW(text, L"%d%s%d", tenths / 10, text::kDecimal.Get(), tenths % 10);
    return text;
}

std::wstring Rate(uint32_t microseconds) {
    return microseconds ? Decimal(1e6 / double(microseconds)) + text::kPerSecond.Get() : std::wstring();
}
