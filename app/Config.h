// Constantes de l'application : tout ce qui règle son comportement dans le code est ici.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "app/Compat.h"

namespace config {

// Le nom, le fichier, l'éditeur et l'identifiant technique sont dans config/identite.cmake, repris
// par app/Identity.h. Le verrou d'instance est commun à toutes les versions (app/Compat.h).
inline constexpr const wchar_t* kInstanceMutex = compat::kInstanceMutex;

// Touches de déplacement par défaut, par position physique (code de scan) :
//   Z 0x11   Q 0x1E   S 0x1F   D 0x20
// Ces positions donnent Z Q S D sur un clavier AZERTY, W A S D sur un QWERTY : ce sont toujours les
// touches de déplacement, quelle que soit la disposition. La macro les joue dans cet ordre, ou dans
// l'autre sens si le profil le demande, à partir de la touche de départ du profil.
inline constexpr int kMoves = 4;
using Moves = std::array<uint16_t, kMoves>;
inline constexpr Moves kDefaultMoves = {0x11, 0x1E, 0x1F, 0x20};

// Rang de la touche jouée après celle de rang `move`. Le sens ne change pas la touche de départ :
// partie de Z, la macro joue Z Q S D ou Z D S Q ; partie de D, elle joue D Z Q S ou D S Q Z.
constexpr int NextMove(int move, bool reversed) { return (move + (reversed ? kMoves - 1 : 1)) % kMoves; }

// Délai entre deux touches, en millisecondes.
inline constexpr int kDelayMin = 20;
inline constexpr int kDelayMax = 300;
inline constexpr int kDelayDefault = 120;

// Sous ce délai (plus de 12 touches par seconde en continu), l'avertissement s'affiche.
inline constexpr int kDelayHumanLimit = 80;

// Raccourcis par défaut (codes de scan, 0x100 = touche étendue).
inline constexpr uint16_t kDefaultToggleKey = 0x43;  // F9
inline constexpr uint16_t kDefaultKillKey = 0x14F;   // Fin

inline constexpr size_t kMaxProfiles = 16;
inline constexpr size_t kMaxNameLength = 28;

// Opacité de la fenêtre, en pour cent. En dessous du minimum, elle ne se verrait plus.
inline constexpr int kOpacityMin = 40;
inline constexpr int kOpacityMax = 100;

// La macro s'arrête d'elle-même si Windows refuse autant d'envois de suite.
inline constexpr int kMaxSendFailures = 3;

// Signature placée dans chaque frappe simulée, pour ne jamais la confondre avec le clavier.
inline constexpr uintptr_t kInjectedTag = 0x53545246;  // "STRF"

}  // namespace config
