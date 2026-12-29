// Identifiants techniques hérités des versions 1.0.0 à 2.1.0. Ils ne sont jamais affichés.
//
// Ils restent pour deux raisons :
//   - deux versions différentes ne doivent jamais tourner en même temps : elles enverraient les
//     touches en double. Toutes les versions partagent donc le même verrou d'instance, le même
//     message « montre-toi » et la même classe de fenêtre ;
//   - les fichiers exportés par une ancienne version doivent rester importables.
// Les dossiers, l'installation et le lancement avec Windows des anciennes versions sont retrouvés
// par leur ancien identifiant (identity::kFormerIds), puis repris sous le nouveau.
#pragma once

namespace compat {

inline constexpr wchar_t kInstanceMutex[] = L"Local\\StrafeMacro.Instance";
inline constexpr wchar_t kShowMessage[] = L"StrafeMacro.Show";
inline constexpr wchar_t kWindowClass[] = L"StrafeMacro.Window";

// En-têtes des fichiers .strafe exportés par les versions 2.0.0 à 2.1.0.
inline constexpr char kFormerProfileHeader[] = "StrafeMacro=profil";
inline constexpr char kFormerEverythingHeader[] = "StrafeMacro=tout";

// Copie temporaire de désinstallation laissée par une ancienne version.
inline constexpr wchar_t kFormerHelperPrefix[] = L"StrafeMacro-retrait-";

}  // namespace compat
