// Identité de l'application, tirée de config/identite.cmake (voir generated/identite.h).
// Aucun nom n'est écrit en dur ailleurs dans le code.
#pragma once

#include "identite.h"

namespace identity {

// Nom officiel, vide tant qu'il n'est pas choisi : l'interface n'affiche alors aucun nom.
inline constexpr wchar_t kOfficialName[] = IDENTITE_NOM;
inline constexpr bool HasOfficialName() { return kOfficialName[0] != L'\0'; }

// Nom affiché là où Windows en exige un (fenêtre, zone de notification, menu Démarrer,
// « Applications installées ») : le nom officiel, sinon un libellé générique.
inline constexpr wchar_t kNameFrench[] = IDENTITE_NOM_FR;
inline constexpr wchar_t kNameEnglish[] = IDENTITE_NOM_EN;

inline constexpr wchar_t kExecutable[] = IDENTITE_FICHIER;  // nom du fichier distribué et installé
// Noms que ce fichier a portés dans des versions précédentes, installées sous le même identifiant, et
// libellés génériques dont elles ont nommé leur raccourci : ils servent à reconnaître leur installation.
inline constexpr const wchar_t* kFormerExecutables[] = {IDENTITE_ANCIENS_FICHIERS};  // terminé par nullptr
inline constexpr wchar_t kGenericFrench[] = IDENTITE_LIBELLE_FR;
inline constexpr wchar_t kGenericEnglish[] = IDENTITE_LIBELLE_EN;
inline constexpr wchar_t kId[] = IDENTITE_ID;               // dossiers et inscriptions, stable
inline constexpr const wchar_t* kFormerIds[] = {IDENTITE_ANCIENS_IDS};  // terminé par nullptr
inline constexpr wchar_t kPublisher[] = IDENTITE_EDITEUR;

}  // namespace identity
