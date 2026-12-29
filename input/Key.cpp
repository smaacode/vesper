// Règles sur les touches et les raccourcis. Aucun appel à Windows ici : ce fichier est testé seul.
#include "input/Key.h"

namespace key {

uint8_t ModifierOf(uint16_t code) {
    switch (code) {
        case kCtrlLeft:
        case kCtrlRight: return kCtrl;
        case kAltLeft:
        case kAltRight: return kAlt;
        case kShiftLeft:
        case kShiftRight: return kShift;
        default: return 0;
    }
}

bool Reserved(uint16_t code) { return code >= kMax || code == kEscape || code == kWinLeft || code == kWinRight; }

std::wstring ModifierNames(uint8_t mods) {
    std::wstring text;
    if (mods & kCtrl) text += L"Ctrl + ";
    if (mods & kAlt) text += L"Alt + ";
    if (mods & kShift) text += L"Shift + ";
    return text;
}

}  // namespace key

std::wstring Shortcut::Name() const { return key::ModifierNames(mods) + key::Name(key); }

bool Shortcut::Overlaps(const Shortcut& other) const {
    if (Empty() || other.Empty()) return false;
    if (key == other.key) return true;  // « F9 » et « Ctrl + F9 » partent ensemble
    // Un modificateur utilisé seul d'un côté et dans une combinaison de l'autre.
    return (key::ModifierOf(key) & other.mods) || (key::ModifierOf(other.key) & mods);
}
