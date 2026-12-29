#include "ui/settings/AdvancedPage.h"

using namespace theme;

namespace {

constexpr float kSwitch = 40;
constexpr float kChip = 70;
constexpr float kChipGap = 6;
constexpr float kButton = 118;

enum Line { kTrayLine, kStartupLine, kAlertsLine, kNoticeLine, kResetLine, kInstallLine };

}  // namespace

AdvancedPage::AdvancedPage() {
    tray_.bounds = WholeRow(kTrayLine);
    tray_.onChange = [this](bool on_) { edit([on_](Settings& s) { s.tray = on_; }); };
    startup_.bounds = WholeRow(kStartupLine);
    startup_.onChange = [this](bool on_) { on.startup(on_); };
    for (int i = 0; i < kAlertCount; ++i) {
        const uint8_t bit = uint8_t(1 << i);  // dans l'ordre de l'énumération Alert
        alerts_[i].bounds = Rect::Line(kRight - float(kAlertCount - i) * kChip - float(kAlertCount - 1 - i) * kChipGap,
                                       Center(kAlertsLine), kChip, kFieldHeight);
        alerts_[i].onChange = [this, bit](bool on_) {
            edit([=](Settings& s) { s.alerts = uint8_t(on_ ? s.alerts | bit : s.alerts & ~bit); });
        };
    }
    notice_.bounds = WholeRow(kNoticeLine);
    notice_.onChange = [this](bool on_) { edit([on_](Settings& s) { s.showNotice = on_; }); };
    reset_.bounds = WholeRow(kResetLine);
    reset_.onChange = [this](bool on_) { edit([on_](Settings& s) { s.resetOnKill = on_; }); };
    install_.bounds = AtRight(kInstallLine, kButton);
    install_.small = true;
    install_.onClick = [this] { on.install(); };

    widgets_ = {&tray_, &startup_, &alerts_[0], &alerts_[1], &alerts_[2], &alerts_[3], &notice_, &reset_, &install_};
}

void AdvancedPage::Localize() {
    const text::Text* labels[] = {&text::kAlertArmedLabel, &text::kAlertProfileLabel, &text::kAlertStoppedLabel,
                                  &text::kAlertSoundLabel};
    for (int i = 0; i < kAlertCount; ++i) alerts_[i].label = *labels[i];
    SetInstallation(installed_, installedVersion_);
}

void AdvancedPage::Load(const Settings& settings, bool animate) {
    tray_.Set(settings.tray, animate);
    for (int i = 0; i < kAlertCount; ++i) alerts_[i].Set((settings.alerts >> i) & 1, animate);
    notice_.Set(settings.showNotice, animate);
    reset_.Set(settings.resetOnKill, animate);
}

void AdvancedPage::SetStartup(setup::Startup state, bool animate) {
    startupState_ = state;
    startup_.Set(state == setup::Startup::On, animate);
}

void AdvancedPage::SetInstallation(bool running, const std::wstring& version) {
    installed_ = running;
    installedVersion_ = version;
    install_.visible = !running;
    install_.Set(version.empty() ? text::kInstallAction : text::kUpdateAction, false, true, false);
}

void AdvancedPage::Draw(Canvas& canvas) {
    DrawLines(canvas);
    DrawName(canvas, kTrayLine, text::kTray);
    DrawNote(canvas, kTrayLine, text::kTrayNote, kSwitch);
    DrawName(canvas, kStartupLine, text::kStartup);
    DrawNote(canvas, kStartupLine,
             startupState_ == setup::Startup::Blocked ? text::kStartupBlocked : text::kStartupNote, kSwitch);
    DrawName(canvas, kAlertsLine, text::kAlerts);
    DrawName(canvas, kNoticeLine, text::kShowNotice);
    DrawNote(canvas, kNoticeLine, text::kShowNoticeNote, kSwitch);
    DrawName(canvas, kResetLine, text::kReset);
    DrawNote(canvas, kResetLine, text::kResetNote, kSwitch);
    DrawName(canvas, kInstallLine, text::kInstall);
    DrawNote(canvas, kInstallLine,
             installed_                  ? std::wstring(text::kInstalledNote)
             : installedVersion_.empty() ? std::wstring(text::kInstallNote)
                                         : text::kInstalledVersion.Get() + installedVersion_,
             install_.visible ? kButton : 0);
    DrawAll(canvas, widgets_);
}
