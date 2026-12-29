#include "ui/ShortcutRow.h"

#include "ui/Strings.h"

using theme::Ink;

namespace {

constexpr float kRefusalTime = 2.6f;

const text::Text& Describe(Refusal reason) {
    switch (reason) {
        case Refusal::KeyboardOnly: return text::kRefusedKeyboard;
        case Refusal::Movement: return text::kRefusedMovement;
        case Refusal::UsedByStrafe: return text::kRefusedStrafe;
        case Refusal::UsedByToggle: return text::kRefusedToggle;
        case Refusal::UsedByNext: return text::kRefusedNext;
        case Refusal::UsedByKill: return text::kRefusedKill;
        default: return text::kRefusedReserved;
    }
}

}  // namespace

std::wstring NameOf(Action action) {
    switch (action) {
        case Action::Strafe: return text::kStrafe;
        case Action::Toggle: return text::kToggle;
        case Action::Next: return text::kNext;
        case Action::Kill: return text::kKill;
        case Action::Forward: return text::kForward;
        case Action::Left: return text::kLeft;
        case Action::Back: return text::kBack;
        case Action::Right: return text::kRight;
        default: return text::kNoRole;
    }
}

std::wstring NameOf(const Profile& profile) { return profile.name.empty() ? text::kMainProfile : profile.name; }

std::wstring Explain(const Verdict& verdict, const Settings& settings) {
    if (verdict.profile < 0 || size_t(verdict.profile) >= settings.profiles.size()) return Describe(verdict.reason);
    return text::kRefusedProfile.Get() + NameOf(settings.profiles[size_t(verdict.profile)]);
}

void ShortcutRow::SetNote(const text::Text& text, Ink ink, bool animate) {
    rest_ = &text;
    restInk_ = ink;
    if (Busy()) return;
    if (animate) note.Set(*rest_, restInk_);
    else note.Snap(*rest_, restInk_);
}

void ShortcutRow::Localize() {
    refusedFor_ = 0;
    if (rest_ && !field.Listening()) note.Snap(*rest_, restInk_);
}

void ShortcutRow::ResetNote() {
    refusedFor_ = 0;
    if (field.Listening()) note.Set(text::kCancelHint, Ink::Secondary);
    else if (rest_) note.Set(*rest_, restInk_);
}

void ShortcutRow::SetListening(bool listening) {
    field.SetListening(listening);
    ResetNote();
}

void ShortcutRow::SetPartial(uint8_t mods, uint16_t key, bool single) {
    if (single) {  // une touche seule, jamais une combinaison
        field.SetPartial(mods ? key::Name(key) : std::wstring());
        return;
    }
    const std::wstring held = key::ModifierNames(mods);
    field.SetPartial(held.empty() ? held : held + L"…");
}

void ShortcutRow::Accept(const std::wstring& name) {
    field.SetListening(false);
    field.SetName(name, true);
    field.Flash();
    ResetNote();
}

void ShortcutRow::Refuse(const std::wstring& reason) {
    refusedFor_ = kRefusalTime;
    note.Set(reason, Ink::Text);
    field.Refuse();
}

bool ShortcutRow::Tick(float dt) {
    bool moving = note.Tick(dt);
    if (refusedFor_ > 0) {
        refusedFor_ -= dt;
        if (refusedFor_ <= 0) ResetNote();
        moving = true;
    }
    return moving;
}
