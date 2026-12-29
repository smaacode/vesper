// Nom affiché de chaque touche, dans la langue de l'interface et la disposition de clavier choisie.
#include <windows.h>

#include "app/Language.h"
#include "input/Key.h"

namespace {

using text::Text;

struct NamedKey {
    uint16_t code;
    Text name;
    Text cap;  // forme courte, pour le clavier dessiné
};

// Touches sans caractère propre. Les autres prennent leur nom dans la disposition active.
constexpr NamedKey kNamedKeys[] = {
    {0x01, {L"Échap", L"Esc"}, {L"Esc", L"Esc"}},
    {0x0E, {L"Retour", L"Backspace"}, {L"Retour", L"Back"}},
    {0x0F, {L"Tab", L"Tab"}, {L"Tab", L"Tab"}},
    {0x1C, {L"Entrée", L"Enter"}, {L"Entrée", L"Enter"}},
    {0x1D, {L"Ctrl gauche", L"Left Ctrl"}, {L"Ctrl", L"Ctrl"}},
    {0x2A, {L"Shift gauche", L"Left Shift"}, {L"Shift", L"Shift"}},
    {0x36, {L"Shift droit", L"Right Shift"}, {L"Shift", L"Shift"}},
    {0x37, {L"Pavé ×", L"Num ×"}, {}},
    {0x38, {L"Alt gauche", L"Left Alt"}, {L"Alt", L"Alt"}},
    {0x39, {L"Espace", L"Space"}, {L"", L""}},
    {0x3A, {L"Verr. maj", L"Caps Lock"}, {L"Verr.", L"Caps"}},
    {0x45, {L"Verr. num", L"Num Lock"}, {}},
    {0x46, {L"Arrêt défil.", L"Scroll Lock"}, {L"Défil", L"Scrl"}},
    {0x47, {L"Pavé 7", L"Num 7"}, {}}, {0x48, {L"Pavé 8", L"Num 8"}, {}}, {0x49, {L"Pavé 9", L"Num 9"}, {}},
    {0x4A, {L"Pavé −", L"Num −"}, {}}, {0x4B, {L"Pavé 4", L"Num 4"}, {}}, {0x4C, {L"Pavé 5", L"Num 5"}, {}},
    {0x4D, {L"Pavé 6", L"Num 6"}, {}}, {0x4E, {L"Pavé +", L"Num +"}, {}}, {0x4F, {L"Pavé 1", L"Num 1"}, {}},
    {0x50, {L"Pavé 2", L"Num 2"}, {}}, {0x51, {L"Pavé 3", L"Num 3"}, {}}, {0x52, {L"Pavé 0", L"Num 0"}, {}},
    {0x53, {L"Pavé .", L"Num ."}, {}},
    {0x54, {L"Impr. écran", L"Print Screen"}, {}},
    {0x110, {L"Piste préc.", L"Previous track"}, {}}, {0x119, {L"Piste suiv.", L"Next track"}, {}},
    {0x11C, {L"Pavé Entrée", L"Num Enter"}, {}},
    {0x11D, {L"Ctrl droit", L"Right Ctrl"}, {L"Ctrl", L"Ctrl"}},
    {0x120, {L"Muet", L"Mute"}, {}}, {0x122, {L"Lecture", L"Play"}, {}}, {0x124, {L"Arrêt média", L"Stop media"}, {}},
    {0x12E, {L"Volume −", L"Volume −"}, {}}, {0x130, {L"Volume +", L"Volume +"}, {}},
    {0x135, {L"Pavé /", L"Num /"}, {}},
    {0x137, {L"Impr. écran", L"Print Screen"}, {L"Impr", L"PrtS"}},
    {0x138, {L"Alt droit", L"Right Alt"}, {L"Alt", L"Alt"}},
    {0x146, {L"Attn", L"Break"}, {}},
    {0x147, {L"Début", L"Home"}, {L"Déb", L"Home"}},
    {0x148, {L"Haut", L"Up"}, {}}, {0x14B, {L"Gauche", L"Left"}, {}},
    {0x14D, {L"Droite", L"Right"}, {}}, {0x150, {L"Bas", L"Down"}, {}},
    {0x149, {L"Page préc.", L"Page Up"}, {}},
    {0x14F, {L"Fin", L"End"}, {L"Fin", L"End"}},
    {0x151, {L"Page suiv.", L"Page Down"}, {}},
    {0x152, {L"Inser", L"Insert"}, {L"Ins", L"Ins"}},
    {0x153, {L"Suppr", L"Delete"}, {L"Sup", L"Del"}},
    {0x15B, {L"Windows", L"Windows"}, {L"Win", L"Win"}},
    {0x15C, {L"Windows", L"Windows"}, {L"Win", L"Win"}},
    {0x15D, {L"Menu", L"Menu"}, {L"Menu", L"Menu"}},
    {key::kPause, {L"Pause", L"Pause"}, {}},
    {key::kMouseRight, {L"Clic droit", L"Right click"}, {}},
    {key::kMouseMiddle, {L"Clic molette", L"Middle click"}, {}},
    {key::kMouseX1, {L"Souris 4", L"Mouse 4"}, {}},
    {key::kMouseX2, {L"Souris 5", L"Mouse 5"}, {}},
};

const NamedKey* Find(uint16_t code) {
    for (const NamedKey& k : kNamedKeys)
        if (k.code == code) return &k;
    return nullptr;
}

int FunctionKey(uint16_t code) {
    if (code >= 0x3B && code <= 0x44) return code - 0x3B + 1;   // F1 à F10
    if (code == 0x57 || code == 0x58) return code - 0x57 + 11;  // F11, F12
    if (code >= 0x64 && code <= 0x6E) return code - 0x64 + 13;  // F13 à F23
    if (code == 0x76) return 24;
    return 0;
}

// Rangées imprimées, à partir de leur premier code de scan.
struct Row {
    uint16_t first;
    const wchar_t* azerty;
    const wchar_t* qwerty;
};
constexpr Row kRows[] = {
    {0x02, L"1234567890)=", L"1234567890-="}, {0x10, L"AZERTYUIOP^$", L"QWERTYUIOP[]"},
    {0x1E, L"QSDFGHJKLMù", L"ASDFGHJKL;'"},   {0x29, L"²", L"`"},
    {0x2B, L"*", L"\\"},                      {0x2C, L"WXCVBN,;:!", L"ZXCVBNM,./"},
    {0x56, L"<", L"\\"},
};

key::Legends g_legends = key::Legends::Windows;

wchar_t Printed(uint16_t code) {
    for (const Row& row : kRows) {
        const wchar_t* keys = g_legends == key::Legends::Azerty ? row.azerty : row.qwerty;
        if (code >= row.first && code < row.first + lstrlenW(keys)) return keys[code - row.first];
    }
    return 0;
}

UINT VkOf(uint16_t code, HKL layout) {
    return MapVirtualKeyExW((code & 0xFF) | ((code & key::kExtended) ? 0xE000u : 0u), MAPVK_VSC_TO_VK_EX, layout);
}

}  // namespace

void key::UseLegends(Legends legends) { g_legends = legends; }

const wchar_t* key::DetectedLayout() {
    const HKL layout = GetKeyboardLayout(0);
    const UINT q = VkOf(0x10, layout), y = VkOf(0x15, layout);
    if (q == 'A') return L"AZERTY";
    if (q == 'Q') return y == 'Z' ? L"QWERTZ" : y == 'Y' ? L"QWERTY" : L"";
    return L"";
}

bool key::IsAnsi() {
    if (g_legends != Legends::Windows) return g_legends == Legends::Qwerty;
    const WORD language = LOWORD(reinterpret_cast<UINT_PTR>(GetKeyboardLayout(0)));
    return language == MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US) && lstrcmpW(DetectedLayout(), L"QWERTY") == 0;
}

std::wstring key::Name(uint16_t code) {
    if (code == kNone) return {};
    wchar_t text[48];
    if (const int n = FunctionKey(code)) {
        wsprintfW(text, L"F%d", n);
        return text;
    }
    if (const NamedKey* named = Find(code)) return named->name;
    if (g_legends != Legends::Windows)
        if (const wchar_t printed = Printed(code)) return std::wstring(1, printed);

    const HKL layout = GetKeyboardLayout(0);
    const UINT vk = VkOf(code, layout);
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::wstring(1, wchar_t(vk));
    if (vk) {
        const UINT ch = MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout) & 0xFFFF;
        if (ch > 0x20) return std::wstring(1, wchar_t(ch));
    }

    const LONG info = LONG(UINT(code & 0xFF) << 16 | ((code & kExtended) ? 1u << 24 : 0u));
    if (GetKeyNameTextW(info, text, ARRAYSIZE(text)) > 0) return text;

    wsprintfW(text, L"0x%02X", code);
    return text;
}

std::wstring key::Cap(uint16_t code) {
    const NamedKey* named = Find(code);
    return named && named->cap.french ? std::wstring(named->cap) : Name(code);
}
