// Apparence de l'interface : palettes, dimensions et styles de texte, et rien ailleurs.
// Les mesures sont en pixels à 100 %.
#pragma once

#include <cstdint>

namespace theme {

// ---------------------------------------------------------------- couleurs

struct Palette {
    uint32_t background;  // fond de la fenêtre
    uint32_t surface;     // panneau, menu, bulles d'aide
    uint32_t border;      // filets, pistes, interrupteurs éteints
    uint32_t text;
    uint32_t secondary;
    uint32_t accent;  // réservé à ce qui agit : macro active, touche jouée, action principale

    // Nuances tirées des précédentes, pour le relief.
    uint32_t key;       // face d'une touche
    uint32_t edge;      // chant d'une touche
    uint32_t pill;      // pastille d'un sélecteur
    uint32_t onAccent;  // texte posé sur le rouge
    float shadow;       // force des ombres
};

inline constexpr Palette kDark = {
    0x121212, 0x1C1C1C, 0x2C2C2C, 0xF5F5F5, 0x888888, 0xFF3333,  //
    0x242424, 0x0E0E0E, 0x2C2C2C, 0xFFFFFF, 2.4f,
};

inline constexpr Palette kLight = {
    0xFAFAFA, 0xFFFFFF, 0xE5E5E5, 0x171717, 0x737373, 0xFF3333,  //
    0xFFFFFF, 0xDADADA, 0xFFFFFF, 0xFFFFFF, 1.0f,
};

// Palette affichée. Pendant un changement de thème, c'est un mélange des deux.
inline Palette& Colors() {
    static Palette shown = kDark;
    return shown;
}

constexpr uint32_t Mix(uint32_t from, uint32_t to, float t) {
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    uint32_t out = 0;
    for (int shift = 0; shift <= 16; shift += 8) {
        const float a = float((from >> shift) & 0xFF), b = float((to >> shift) & 0xFF);
        out |= uint32_t(a + (b - a) * t + 0.5f) << shift;
    }
    return out;
}

constexpr Palette Mix(const Palette& a, const Palette& b, float t) {
    return {
        Mix(a.background, b.background, t), Mix(a.surface, b.surface, t),
        Mix(a.border, b.border, t),         Mix(a.text, b.text, t),
        Mix(a.secondary, b.secondary, t),   Mix(a.accent, b.accent, t),
        Mix(a.key, b.key, t),               Mix(a.edge, b.edge, t),
        Mix(a.pill, b.pill, t),             Mix(a.onAccent, b.onAccent, t),
        a.shadow + (b.shadow - a.shadow) * t,
    };
}

// Rôle d'un texte. La couleur est cherchée au moment du dessin, dans la palette affichée.
enum class Ink : uint8_t { Text, Secondary, OnAccent };

inline uint32_t Color(Ink ink) {
    const Palette& c = Colors();
    switch (ink) {
        case Ink::Secondary: return c.secondary;
        case Ink::OnAccent: return c.onAccent;
        default: return c.text;
    }
}

// Le logo garde ses couleurs d'origine dans les deux thèmes.
inline constexpr uint32_t kLogoRed = 0xFF3333;
inline constexpr uint32_t kLogoInk = 0x111111;
inline constexpr uint32_t kLogoKey = 0xFFFFFF;

// ---------------------------------------------------------------- dimensions

// Fenêtre : une barre, un panneau commun à toutes les pages, une ligne de bas de page.
inline constexpr float kWidth = 720;
inline constexpr float kHeight = 320;
inline constexpr float kBarHeight = 40;
inline constexpr float kMargin = 16;
inline constexpr float kPanelTop = kBarHeight + 12;
inline constexpr float kPanelHeight = 228;
inline constexpr float kPanelBottom = kPanelTop + kPanelHeight;
inline constexpr float kPanelWidth = kWidth - 2 * kMargin;
inline constexpr float kPanelRight = kMargin + kPanelWidth;
inline constexpr float kPadding = 24;  // à l'intérieur du panneau
inline constexpr float kFooter = (kPanelBottom + kHeight) / 2;  // centre de la ligne de bas de page

// Accueil compact : la barre et deux lignes, à garder dans un coin de l'écran.
inline constexpr float kCompactWidth = 400;
inline constexpr float kCompactHeight = 136;

inline constexpr float kPanelRadius = 8;
inline constexpr float kControlRadius = 6;
inline constexpr float kControlHeight = 34;

// Touches : une unité de clavier, comme sur le matériel.
inline constexpr float kKeySize = 44;
inline constexpr float kKeyGap = 6;
inline constexpr float kKeyRadius = 7;
inline constexpr float kKeyTravel = 2;  // enfoncement

}  // namespace theme

// ---------------------------------------------------------------- texte

enum class Type { Label, Strong, Key, Caption, Number, Unit, Title, Body, Small, Legend, Count };

namespace theme {

struct TextStyle {
    float size, lineHeight;
    int weight;      // 400 courant, 500 moyen, 600 demi-gras
    float tracking;  // en fraction de la taille
    bool tabular;    // chiffres de largeur fixe
};

inline constexpr wchar_t kFontFamily[] = L"Schibsted Grotesk";
inline constexpr wchar_t kFallbackFamily[] = L"Segoe UI";

inline constexpr TextStyle kTextStyles[int(Type::Count)] = {
    /* Label   */ {13, 18, 500, 0, false},
    /* Strong  */ {13, 18, 600, 0, false},
    /* Key     */ {13, 18, 600, 0, false},
    /* Caption */ {12, 16, 500, 0, false},
    /* Number  */ {24, 28, 600, -0.02f, true},
    /* Unit    */ {12.5f, 18, 500, 0, false},
    /* Title   */ {17, 23, 600, -0.005f, false},
    /* Body    */ {13, 20, 400, 0, false},
    /* Small   */ {11.5f, 16, 400, 0, false},
    /* Legend  */ {9.5f, 12, 600, 0, false},
};

}  // namespace theme
