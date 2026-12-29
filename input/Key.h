// Identité d'une touche, raccourcis, noms affichés et règles de conflit.
#pragma once

#include <cstdint>
#include <string>

#include "app/Config.h"

// Une touche est identifiée par sa position physique, pas par le caractère produit :
// le raccourci reste valable si la disposition du clavier ou Verr. num change.
namespace key {

inline constexpr uint16_t kNone = 0;
inline constexpr uint16_t kExtended = 0x100;  // préfixe E0
inline constexpr uint16_t kPause = 0x21D;     // préfixe E1 (touche Pause)
inline constexpr uint16_t kMouse = 0x400;     // bouton de souris
inline constexpr uint16_t kMouseRight = kMouse | 2;
inline constexpr uint16_t kMouseMiddle = kMouse | 3;
inline constexpr uint16_t kMouseX1 = kMouse | 4;
inline constexpr uint16_t kMouseX2 = kMouse | 5;
inline constexpr uint16_t kMax = 0x800;

inline constexpr uint16_t kEscape = 0x01;
inline constexpr uint16_t kCtrlLeft = 0x1D;
inline constexpr uint16_t kCtrlRight = 0x11D;
inline constexpr uint16_t kShiftLeft = 0x2A;
inline constexpr uint16_t kShiftRight = 0x36;
inline constexpr uint16_t kAltLeft = 0x38;
inline constexpr uint16_t kAltRight = 0x138;
inline constexpr uint16_t kWinLeft = 0x15B;
inline constexpr uint16_t kWinRight = 0x15C;

enum Modifier : uint8_t { kCtrl = 1, kAlt = 2, kShift = 4 };

// Modificateur porté par la touche, ou 0 si ce n'en est pas un.
uint8_t ModifierOf(uint16_t code);

inline bool IsMouse(uint16_t code) { return (code & kMouse) != 0; }

// Touches que l'application ne prend jamais : Échap annule une saisie, Windows ouvre le menu Démarrer.
bool Reserved(uint16_t code);

// Lettres imprimées sur le clavier. Par défaut, celles de la disposition active dans Windows.
enum class Legends : uint8_t { Windows, Azerty, Qwerty };
void UseLegends(Legends legends);
bool IsAnsi();  // vrai pour un clavier américain : longue touche Shift, Entrée sur une rangée
const wchar_t* DetectedLayout();  // « AZERTY », « QWERTY », « QWERTZ », ou vide si c'en est une autre

// Nom lisible, dans la disposition de clavier choisie (« Shift gauche », « F9 », « Fin »).
std::wstring Name(uint16_t code);

// Nom court, pour une touche dessinée (« Ctrl », « Suppr »).
std::wstring Cap(uint16_t code);

// Modificateurs suivis de « + », par exemple « Ctrl + Shift + ».
std::wstring ModifierNames(uint8_t mods);

}  // namespace key

struct Shortcut {
    uint16_t key = key::kNone;
    uint8_t mods = 0;  // modificateurs exigés en plus de la touche

    bool Empty() const { return key == key::kNone; }
    bool operator==(const Shortcut& o) const { return key == o.key && mods == o.mods; }
    bool operator!=(const Shortcut& o) const { return !(*this == o); }

    std::wstring Name() const;

    // Vrai si appuyer sur l'un peut aussi déclencher l'autre.
    bool Overlaps(const Shortcut& other) const;
};

// Rôles qu'une touche peut avoir. Le strafe et les déplacements appartiennent à un profil, les
// autres valent pour toute l'application.
enum class Action : uint8_t { Strafe, Toggle, Next, Kill, Forward, Left, Back, Right, Count };

inline constexpr int kActions = int(Action::Count);
inline constexpr Action kSharedActions[] = {Action::Toggle, Action::Next, Action::Kill};

constexpr bool IsMove(Action action) { return action >= Action::Forward && action <= Action::Right; }
constexpr int MoveIndex(Action action) { return int(action) - int(Action::Forward); }
constexpr Action MoveAction(int index) { return Action(int(Action::Forward) + index); }
// Rôles tenus par une touche seule, jamais par une combinaison.
constexpr bool SingleKey(Action action) { return action == Action::Strafe || IsMove(action); }

// Raison du refus d'une touche proposée.
enum class Refusal : uint8_t {
    None, Reserved, KeyboardOnly, Movement, UsedByStrafe, UsedByToggle, UsedByNext, UsedByKill
};
