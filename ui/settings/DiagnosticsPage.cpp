#include "ui/settings/DiagnosticsPage.h"

#include "ui/StatusLine.h"

using namespace theme;

namespace {

constexpr float kStep = 28;
constexpr float kCopiedTime = 1.6f;

constexpr float Line(int index) { return kPanelTop + 30 + float(index) * kStep; }

void DrawPair(Canvas& canvas, float x, float width, int line, const std::wstring& name, const std::wstring& value) {
    const Palette& c = Colors();
    const Rect row = Rect::Line(x, Line(line), width, 18);
    canvas.Text(Type::Caption, name, row, Align::Left, c.secondary);
    canvas.Text(Type::Caption, value, row, Align::Right, c.text);
}

std::wstring Whole(uint64_t value) {
    wchar_t text[24];
    wsprintfW(text, L"%I64u", value);
    return text;
}

const text::Text& Name(integrity::Program state) {
    using integrity::Program;
    switch (state) {
        case Program::Verified: return text::kProgramVerified;
        case Program::Sound: return text::kProgramSound;
        case Program::Modified: return text::kProgramModified;
        case Program::Damaged: return text::kProgramDamaged;
        default: return text::kProgramUnreadable;
    }
}

const text::Text& Name(integrity::Signature state) {
    using integrity::Signature;
    return state == Signature::Valid  ? text::kSignatureValid
           : state == Signature::None ? text::kSignatureNone
                                      : text::kSignatureInvalid;
}

}  // namespace

DiagnosticsPage::DiagnosticsPage() {
    constexpr float kRightColumn = kLeft + kWidth / 2 + 16;
    check_.bounds = Rect::Line(kRightColumn, Line(6), kRight - kRightColumn, 30);
    check_.small = true;
    check_.onClick = [this] { Check(); };
    copy_.bounds = Rect::Line(kRight - 60, Line(4), 60, 22);
    copy_.align = Align::Right;
    copy_.visible = false;
    copy_.onClick = [this] {
        on.copy(hash_);
        copy_.label = text::kCopied;
        copiedFor_ = kCopiedTime;
    };
    widgets_ = {&check_, &copy_};
}

void DiagnosticsPage::Localize() {
    check_.Set(text::kCheck, false, true, false);
    copy_.label = text::kCopy;
}

void DiagnosticsPage::Shown(bool visible) { on.watch(visible); }

void DiagnosticsPage::Check() {
    findings_ = on.check();
    hash_.assign(findings_.program.hash.begin(), findings_.program.hash.end());
    checked_ = true;
    copy_.visible = !hash_.empty();
    shown_.Snap(0);
    shown_.To(1);
}

bool DiagnosticsPage::Tick(float dt) {
    bool moving = View::Tick(dt);
    moving |= shown_.Tick(dt);
    if (copiedFor_ > 0) {
        copiedFor_ -= dt;
        if (copiedFor_ <= 0) copy_.label = text::kCopy;
        moving = true;
    }
    return moving;
}

void DiagnosticsPage::DrawFindings(Canvas& canvas) const {
    constexpr float kX = kLeft + kWidth / 2 + 16;
    constexpr float kColumn = kRight - kX;
    const Palette& c = Colors();
    const std::wstring settings =
        !findings_.saved      ? std::wstring(text::kSettingsNone)
        : findings_.ignored   ? Whole(uint64_t(findings_.ignored)) +
                                  (findings_.ignored > 1 ? text::kIgnoredLines : text::kIgnoredLine).Get()
                              : std::wstring(text::kSettingsSound);
    // L'état du programme est une phrase : il a sa propre ligne, sous son nom.
    const bool sound = findings_.program.program == integrity::Program::Verified ||
                       findings_.program.program == integrity::Program::Sound;
    canvas.Text(Type::Caption, text::kProgram, Rect::Line(kX, Line(0), kColumn, 18), Align::Left, c.secondary);
    canvas.Text(Type::Caption, Name(findings_.program.program), Rect::Line(kX, Line(1) - 8, kColumn, 18), Align::Left,
                sound ? c.text : c.accent);
    DrawPair(canvas, kX, kColumn, 2, text::kSignature, Name(findings_.program.signature));
    DrawPair(canvas, kX, kColumn, 3, text::kSettingsFile, settings);
    if (hash_.size() == 64)
        canvas.Text(Type::Caption, std::wstring(text::kHash) + L"  " + hash_.substr(0, 8) + L"…" + hash_.substr(56),
                    Rect::Line(kX, Line(4), kColumn, 18), Align::Left, c.secondary);
}

void DiagnosticsPage::Draw(Canvas& canvas) {
    const Palette& c = Colors();
    const float middle = kLeft + kWidth / 2;
    const float column = kWidth / 2 - 16;
    canvas.Line(middle, kPanelTop, middle, kPanelBottom, c.border);

    const bool playing = reading_.average != 0;
    const std::wstring idle = text::kNotMeasured;
    const std::wstring milliseconds = std::wstring(L" ") + text::kMilliseconds.Get();
    DrawPair(canvas, kLeft, column, 0, text::kProcessor, Decimal(reading_.usage.processor) + L" %");
    DrawPair(canvas, kLeft, column, 1, text::kMemory,
             Decimal(double(reading_.usage.memory) / (1024 * 1024)) + text::kMegabytes.Get());
    DrawPair(canvas, kLeft, column, 2, text::kHandles, Whole(reading_.usage.handles));
    DrawPair(canvas, kLeft, column, 3, text::kFrameTime, Decimal(reading_.frame) + milliseconds);
    DrawPair(canvas, kLeft, column, 4, text::kRunningFor, Whole(reading_.usage.minutes) + text::kMinutes.Get());
    DrawPair(canvas, kLeft, column, 5, text::kFrequency, playing ? Rate(reading_.average) : idle);
    DrawPair(canvas, kLeft, column, 6, text::kRegularity,
             playing ? text::kPlusMinus.Get() + Decimal(reading_.deviation / 1000.0) + milliseconds : idle);

    const float shown = checked_ ? motion::Clamp01(shown_) : 0;
    if (shown < 1)
        canvas.Text(Type::Caption, text::kCheckHint, {middle + 16, Line(0) - 9, column, 80}, Align::Left, c.secondary,
                    1 - shown, true);
    if (checked_) {
        Canvas::Group group(canvas, shown, 0, 6 * (1 - shown));
        DrawFindings(canvas);
        if (copy_.visible) copy_.Draw(canvas);
    }
    check_.Draw(canvas);
}
