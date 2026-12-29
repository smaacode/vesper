// Tous les textes de l'interface, en français puis en anglais.
#pragma once

#include "app/Identity.h"
#include "app/Language.h"

namespace text {

// ---------------------------------------------------------------- Accueil
inline constexpr Text kNoTrigger{L"Choisir une touche de strafe", L"Choose a strafe key"};
inline constexpr Text kActive{L"Macro active", L"Macro active"};
inline constexpr Text kRunning{L"Macro en cours", L"Macro running"};
inline constexpr Text kInactive{L"Macro inactive", L"Macro inactive"};
inline constexpr Text kLocked{L"Macro en pause", L"Macro paused"};
inline constexpr Text kStopped{L"Macro arrêtée", L"Macro stopped"};

inline constexpr Text kHintChoose{L"Cliquez sur Choisir, puis appuyez sur la touche voulue.",
                                  L"Click Choose, then press the key you want."};
inline constexpr Text kHintListening{L"Clavier, clic droit, molette ou bouton latéral.",
                                     L"Keyboard, right click, wheel or side button."};
inline constexpr Text kHintActive{L"Maintenez la touche pour jouer la séquence.",
                                  L"Hold the key to play the sequence."};
inline constexpr Text kHintRunning{L"Relâchez la touche pour arrêter.", L"Release the key to stop."};
inline constexpr Text kHintInactive{L"Activez la macro, puis maintenez la touche.",
                                    L"Turn the macro on, then hold the key."};
inline constexpr Text kHintLocked{L"Elle reprendra au déverrouillage de Windows.",
                                  L"It resumes when Windows is unlocked."};
inline constexpr Text kHintStopped{L"Windows refuse les touches simulées.", L"Windows refuses the simulated keys."};

inline constexpr Text kAlwaysOn{L"Always On", L"Always On"};
inline constexpr Text kToggleMode{L"Toggle", L"Toggle"};
inline constexpr Text kArm{L"Activer", L"Turn on"};
inline constexpr Text kDisarm{L"Désactiver", L"Turn off"};
inline constexpr Text kAlwaysArmed{L"Toujours active", L"Always active"};

// Bulle d'aide du bouton de sens, suivie des touches dans l'ordre qu'il ferait jouer.
inline constexpr Text kReverse{L"Inverser : ", L"Reverse: "};

// Touche de départ de la séquence : la touche qui l'est, puis l'offre de le devenir, suivie du nom de la
// touche. Les deux suivants disent la même chose dans la ligne d'aide de l'accueil, l'un avant le nom de
// la touche et un point, l'autre après ce nom. Les deux derniers complètent une ligne : le rôle d'une
// touche, la description d'un profil.
inline constexpr Text kStartKey{L"Touche de départ", L"Start key"};
inline constexpr Text kStartWith{L"Commencer par ", L"Start with "};
inline constexpr Text kHintStartWith{L"Cliquez pour commencer par ", L"Click to start with "};
inline constexpr Text kHintStartKey{L" est la touche de départ.", L" is the start key."};
inline constexpr Text kAlsoStartKey{L", touche de départ", L", start key"};
inline constexpr Text kStartsFrom{L"départ ", L"from "};

inline constexpr Text kSpeed{L"Vitesse", L"Speed"};
inline constexpr Text kMilliseconds{L"ms", L"ms"};
inline constexpr Text kSlow{L"Lente", L"Slow"};
inline constexpr Text kFast{L"Rapide", L"Fast"};
inline constexpr Text kTooFast{L"Plus rapide qu’une frappe humaine habituelle", L"Faster than people usually type"};
inline constexpr Text kPerSecond{L" touches/s", L" keys/s"};
inline constexpr Text kDecimal{L",", L"."};

inline constexpr Text kManageProfiles{L"Gérer les profils", L"Manage profiles"};
inline constexpr Text kRules{L"Vérifiez le règlement du jeu ou du serveur : les macros peuvent y être interdites.",
                             L"Check the rules of the game or server: macros may be forbidden there."};
inline constexpr Text kKillReminder{L"Arrêt d’urgence :", L"Emergency stop:"};

// ---------------------------------------------------------------- saisie d'une touche
inline constexpr Text kListening{L"Appuyez…", L"Press…"};
inline constexpr Text kUnset{L"Choisir", L"Choose"};
inline constexpr Text kCancelHint{L"Échap pour annuler", L"Esc to cancel"};

inline constexpr Text kRefusedReserved{L"Touche réservée à Windows", L"Reserved for Windows"};
inline constexpr Text kRefusedKeyboard{L"Une touche du clavier, sans Ctrl, Alt ni Shift",
                                       L"A keyboard key, not Ctrl, Alt or Shift"};
inline constexpr Text kRefusedMovement{L"Déjà une touche de déplacement", L"Already a movement key"};
inline constexpr Text kRefusedStrafe{L"Déjà utilisée pour le strafe", L"Already used to strafe"};
inline constexpr Text kRefusedToggle{L"Déjà utilisée pour activer / désactiver", L"Already used to turn on / off"};
inline constexpr Text kRefusedNext{L"Déjà utilisée pour changer de profil", L"Already used to switch profile"};
inline constexpr Text kRefusedKill{L"Déjà utilisée pour l’arrêt d’urgence", L"Already used for the emergency stop"};
inline constexpr Text kRefusedProfile{L"Utilisée par le profil ", L"Used by the profile "};

// ---------------------------------------------------------------- rôles des touches
inline constexpr Text kStrafe{L"Touche de strafe", L"Strafe key"};
inline constexpr Text kToggle{L"Activer / désactiver", L"Turn on / off"};
inline constexpr Text kNext{L"Profil suivant", L"Next profile"};
inline constexpr Text kKill{L"Arrêt d’urgence", L"Emergency stop"};
inline constexpr Text kForward{L"Avancer", L"Forward"};
inline constexpr Text kLeft{L"Gauche", L"Left"};
inline constexpr Text kBack{L"Reculer", L"Back"};
inline constexpr Text kRight{L"Droite", L"Right"};

// ---------------------------------------------------------------- Paramètres
inline constexpr Text kProfiles{L"Profils", L"Profiles"};
inline constexpr Text kKeys{L"Touches", L"Keys"};
inline constexpr Text kKeyboard{L"Clavier", L"Keyboard"};
inline constexpr Text kInterface{L"Interface", L"Interface"};
inline constexpr Text kAdvanced{L"Avancé", L"Advanced"};
inline constexpr Text kDiagnostics{L"Diagnostic", L"Diagnostics"};
inline constexpr Text kRemoval{L"Désinstallation", L"Uninstall"};

inline constexpr Text kSaved{L"Les modifications sont enregistrées automatiquement.",
                             L"Changes are saved automatically."};
inline constexpr Text kSaveFailed{L"Réglages non enregistrés : le dossier de l’application n’est pas accessible.",
                                  L"Settings not saved: the application folder is not accessible."};
inline constexpr Text kConfirm{L"Cliquer encore pour confirmer", L"Click again to confirm"};

// Profils
inline constexpr Text kMainProfile{L"Principal", L"Main"};
inline constexpr Text kNewProfile{L"Nouveau profil", L"New profile"};
inline constexpr Text kNew{L"Nouveau", L"New"};
inline constexpr Text kRename{L"Renommer", L"Rename"};
inline constexpr Text kDuplicate{L"Dupliquer", L"Duplicate"};
inline constexpr Text kImport{L"Importer", L"Import"};
inline constexpr Text kExport{L"Exporter", L"Export"};
inline constexpr Text kDelete{L"Supprimer", L"Delete"};
inline constexpr Text kNoKey{L"sans touche", L"no key"};
inline constexpr Text kReversed{L"sens inverse", L"reversed"};
inline constexpr Text kRestoreProfile{L"Rétablir ce profil", L"Reset this profile"};
inline constexpr Text kProfileFile{L"Profil de macro", L"Macro profile"};
inline constexpr Text kEverythingFile{L"Tous les profils et réglages", L"All profiles and settings"};
inline constexpr Text kExported{L"Fichier enregistré.", L"File saved."};
inline constexpr Text kExportFailed{L"Ce fichier n’a pas pu être écrit.", L"This file could not be written."};
inline constexpr Text kImported{L"Profil ajouté.", L"Profile added."};
inline constexpr Text kImportFailed{L"Ce fichier ne contient pas de profil de macro.",
                                    L"This file holds no macro profile."};
inline constexpr Text kTooMany{L"Seize profiles au maximum.", L"Sixteen profiles at most."};
inline constexpr Text kAskDeleteProfile{L"Supprimer le profil « ", L"Delete the profile “"};
inline constexpr Text kAskEnd{L" » ?", L"”?"};
inline constexpr Text kAskReplace{L"Remplacer tous les réglages par ceux de ce fichier ?",
                                  L"Replace all settings with those in this file?"};
inline constexpr Text kReplace{L"Remplacer", L"Replace"};
inline constexpr Text kReplacedAll{L"Réglages remplacés.", L"Settings replaced."};

// Touches
inline constexpr Text kStrafeNote{L"À maintenir pour jouer la séquence", L"Hold it to play the sequence"};
inline constexpr Text kMoves{L"Déplacement", L"Movement"};
inline constexpr Text kMovesNote{L"Jouées dans cet ordre", L"Played in this order"};
inline constexpr Text kMovesReversedNote{L"Jouées en sens inverse", L"Played in reverse order"};
inline constexpr Text kToggleNote{L"En mode Toggle uniquement", L"In Toggle mode only"};
inline constexpr Text kNextNote{L"Passe d’un profil à l’autre", L"Cycles through profiles"};
inline constexpr Text kKillNote{L"Relâche tout et ferme l’application", L"Releases everything and quits"};
inline constexpr Text kLayout{L"Clavier", L"Keyboard"};
inline constexpr Text kLayoutNote{L"Lettres affichées", L"Letters shown"};
inline constexpr Text kLayoutDetected{L"Détecté : ", L"Detected: "};
inline constexpr Text kAutomatic{L"Auto", L"Auto"};
inline constexpr Text kRestoreKeys{L"Rétablir les touches", L"Reset the keys"};
inline constexpr Text kClear{L"Retirer", L"Clear"};

// Clavier virtuel
inline constexpr Text kTest{L"Tester", L"Test"};
inline constexpr Text kStopTest{L"Arrêter", L"Stop"};
inline constexpr Text kKeyboardHint{L"Cliquez sur une touche pour changer son rôle.",
                                    L"Click a key to change its role."};
inline constexpr Text kKeyboardFooter{L"Le test joue la macro dans cette fenêtre seulement, sans lancer de jeu.",
                                      L"The test plays the macro in this window only, no game needed."};
inline constexpr Text kNoRole{L"sans rôle", L"no role"};
inline constexpr Text kRemoveRole{L"Retirer le rôle", L"Remove the role"};
inline constexpr Text kInOrder{L"dans l’ordre", L"in order"};
inline constexpr Text kOutOfOrder{L"ordre incorrect", L"wrong order"};
inline constexpr Text kMeasuring{L"Mesure en cours…", L"Measuring…"};
inline constexpr Text kPlusMinus{L"± ", L"± "};
inline constexpr Text kColon{L" : ", L": "};

// Interface
inline constexpr Text kTheme{L"Thème", L"Theme"};
inline constexpr Text kDarkTheme{L"Sombre", L"Dark"};
inline constexpr Text kLightTheme{L"Clair", L"Light"};
inline constexpr Text kLanguage{L"Langue", L"Language"};
inline constexpr Text kMotion{L"Animations", L"Animations"};
inline constexpr Text kMotionFull{L"Complètes", L"Full"};
inline constexpr Text kMotionReduced{L"Réduites", L"Reduced"};
inline constexpr Text kMotionNone{L"Aucune", L"None"};
inline constexpr Text kMotionBySystem{L"Windows les coupe", L"Off in Windows"};  // colonne étroite
inline constexpr Text kSize{L"Taille de l’accueil", L"Home size"};
inline constexpr Text kExtended{L"Étendue", L"Full"};
inline constexpr Text kCompact{L"Compacte", L"Compact"};
inline constexpr Text kOpacity{L"Opacité", L"Opacity"};
inline constexpr Text kOnTop{L"Premier plan", L"Always on top"};
inline constexpr Text kOnTopNote{L"Reste au-dessus des autres fenêtres", L"Stays above the other windows"};
inline constexpr Text kRestoreInterface{L"Rétablir l’interface", L"Reset the interface"};

// Avancé
inline constexpr Text kTray{L"Zone de notification", L"Notification area"};
inline constexpr Text kTrayNote{L"Réduire y range la fenêtre", L"Minimizing hides the window there"};
inline constexpr Text kStartup{L"Lancer avec Windows", L"Start with Windows"};
inline constexpr Text kStartupNote{L"Fenêtre réduite", L"Minimized window"};
inline constexpr Text kStartupBlocked{L"Coupé dans les paramètres de Windows", L"Turned off in Windows settings"};
inline constexpr Text kAlerts{L"Notifications", L"Notifications"};
inline constexpr Text kAlertArmedLabel{L"Activation", L"On / off"};
inline constexpr Text kAlertProfileLabel{L"Profil", L"Profile"};
inline constexpr Text kAlertStoppedLabel{L"Arrêt", L"Stop"};
inline constexpr Text kAlertSoundLabel{L"Son", L"Sound"};
inline constexpr Text kShowNotice{L"Avertissement", L"Notice"};
inline constexpr Text kShowNoticeNote{L"Rappel du règlement au lancement", L"Reminder about game rules at startup"};
inline constexpr Text kReset{L"Effacer les réglages", L"Erase the settings"};
inline constexpr Text kResetNote{L"À chaque arrêt d’urgence", L"At every emergency stop"};
inline constexpr Text kInstall{L"Installation", L"Installation"};
inline constexpr Text kInstallNote{L"Menu Démarrer et liste des applications", L"Start menu and list of apps"};
inline constexpr Text kInstallAction{L"Installer", L"Install"};
inline constexpr Text kUpdateAction{L"Mettre à jour", L"Update"};
inline constexpr Text kInstalledNote{L"Installée sur ce PC", L"Installed on this PC"};
inline constexpr Text kInstalledVersion{L"Version installée : ", L"Installed version: "};
inline constexpr Text kRestoreAdvanced{L"Rétablir ces réglages", L"Reset these settings"};
inline constexpr Text kAskInstall{L"Installer l’application pour votre compte Windows ?",
                                  L"Install the application for your Windows account?"};
inline constexpr Text kAskUpdate{L"Mettre à jour la version installée ?", L"Update the installed version?"};
inline constexpr Text kItemCurrent{L"Le fichier ouvert en ce moment", L"The file open right now"};
inline constexpr Text kInstallFailed{L"L’installation n’a pas abouti. Rien n’a été laissé derrière elle.",
                                     L"The installation did not complete. Nothing was left behind."};

// Diagnostic
inline constexpr Text kProcessor{L"Processeur", L"Processor"};
inline constexpr Text kMemory{L"Mémoire", L"Memory"};
inline constexpr Text kMegabytes{L" Mo", L" MB"};
inline constexpr Text kFrequency{L"Fréquence de la macro", L"Macro rate"};
inline constexpr Text kRegularity{L"Régularité", L"Regularity"};
inline constexpr Text kFrameTime{L"Dessin d’une image", L"Time to draw a frame"};
inline constexpr Text kHandles{L"Ressources ouvertes", L"Open handles"};
inline constexpr Text kRunningFor{L"Lancée depuis", L"Running for"};
inline constexpr Text kMinutes{L" min", L" min"};
inline constexpr Text kNotMeasured{L"macro à l’arrêt", L"macro stopped"};
inline constexpr Text kCheck{L"Vérifier", L"Check"};
inline constexpr Text kProgram{L"Programme", L"Program"};
inline constexpr Text kProgramVerified{L"identique à son empreinte", L"identical to its checksum"};
inline constexpr Text kProgramSound{L"intact, sans empreinte à comparer", L"intact, no checksum to compare with"};
inline constexpr Text kProgramModified{L"différent de son empreinte", L"differs from its checksum"};
inline constexpr Text kProgramDamaged{L"abîmé ou modifié", L"damaged or modified"};
inline constexpr Text kProgramUnreadable{L"illisible", L"unreadable"};
inline constexpr Text kSignature{L"Signature", L"Signature"};
inline constexpr Text kSignatureValid{L"valide", L"valid"};
inline constexpr Text kSignatureNone{L"aucune", L"none"};
inline constexpr Text kSignatureInvalid{L"non valide", L"not valid"};
inline constexpr Text kSettingsFile{L"Réglages", L"Settings"};
inline constexpr Text kSettingsSound{L"lisibles", L"readable"};
inline constexpr Text kSettingsNone{L"pas encore enregistrés", L"not saved yet"};
inline constexpr Text kIgnoredLine{L" ligne ignorée", L" ignored line"};
inline constexpr Text kIgnoredLines{L" lignes ignorées", L" ignored lines"};
inline constexpr Text kHash{L"SHA-256", L"SHA-256"};
inline constexpr Text kCopy{L"Copier", L"Copy"};
inline constexpr Text kCopied{L"Copiée", L"Copied"};
inline constexpr Text kCheckHint{L"Compare le programme à son empreinte et relit les réglages.",
                                 L"Compares the program with its checksum and reads the settings again."};
inline constexpr Text kOffline{L"Mesures faites sur ce PC : elles ne sont ni envoyées ni conservées.",
                               L"Measured on this PC: neither sent nor kept."};

// Désinstallation
inline constexpr Text kStandard{L"Standard", L"Standard"};
inline constexpr Text kComplete{L"Complète", L"Complete"};
inline constexpr Text kStandardNote{L"Retire l’application. Vos réglages et vos profils restent sur ce PC.",
                                    L"Removes the application. Your settings and profiles stay on this PC."};
inline constexpr Text kCompleteNote{
    L"Retire l’application, vos réglages, vos profils, le cache et les fichiers temporaires.",
    L"Removes the application, your settings, your profiles, the cache and temporary files."};
inline constexpr Text kHardReset{L"Hard Reset", L"Hard Reset"};
inline constexpr Text kHardResetNote{
    L"Efface toutes les données et remet l’application dans son état d’origine, sans la retirer.",
    L"Erases all data and returns the application to its original state, without removing it."};
inline constexpr Text kUninstall{L"Désinstaller…", L"Uninstall…"};
inline constexpr Text kResetAll{L"Tout effacer…", L"Erase everything…"};
inline constexpr Text kRemovalFooter{L"Un récapitulatif s’affiche avant toute suppression.",
                                     L"A summary is shown before anything is deleted."};
inline constexpr Text kAskUninstall{L"Désinstaller l’application ?", L"Uninstall the application?"};
inline constexpr Text kAskReset{L"Effacer toutes les données de l’application ?", L"Erase all application data?"};
inline constexpr Text kUninstallAction{L"Désinstaller", L"Uninstall"};
inline constexpr Text kResetAction{L"Tout effacer", L"Erase everything"};
inline constexpr Text kCancel{L"Annuler", L"Cancel"};
inline constexpr Text kFinish{L"Terminer", L"Finish"};
inline constexpr Text kContinue{L"Continuer", L"Continue"};

inline constexpr Text kDeleted{L"Définitivement supprimé", L"Permanently deleted"};
inline constexpr Text kKept{L"Conservé", L"Kept"};
inline constexpr Text kReplaced{L"Remplacé", L"Replaced"};
inline constexpr Text kAdded{L"Ajouté", L"Added"};
inline constexpr Text kCreated{L"Créé", L"Created"};
inline constexpr Text kRemoved{L"Supprimé", L"Deleted"};
inline constexpr Text kRemovedAtExit{L"Supprimé à la fermeture de cette fenêtre", L"Deleted when this window closes"};
inline constexpr Text kNotRemoved{L"N’a pas pu être supprimé", L"Could not be deleted"};

inline constexpr Text kItemProgram{L"Programme", L"Program"};
inline constexpr Text kItemShortcut{L"Raccourci du menu Démarrer", L"Start menu shortcut"};
inline constexpr Text kItemEntry{L"Inscription dans Windows", L"Entry in Windows"};
inline constexpr Text kItemStartup{L"Lancement avec Windows", L"Start with Windows"};
inline constexpr Text kItemSettings{L"Réglages et profils", L"Settings and profiles"};
inline constexpr Text kItemJournal{L"Journal d’erreurs", L"Error log"};
inline constexpr Text kItemTemporary{L"Fichier temporaire", L"Temporary file"};
inline constexpr Text kItemFolder{L"Dossier", L"Folder"};
inline constexpr Text kItemFolderShared{L"Dossier, il contient d’autres fichiers", L"Folder, it holds other files"};
inline constexpr Text kItemProfile{L"Profil", L"Profile"};
inline constexpr Text kItemOthers{L"Les autres profils et réglages", L"The other profiles and settings"};
inline constexpr Text kNothingElse{L"Rien d’autre : vos fichiers et Windows ne sont pas touchés.",
                                   L"Nothing else: your files and Windows are left alone."};
inline constexpr Text kItemNoData{L"Aucune donnée enregistrée", L"No saved data"};

inline constexpr Text kUninstalled{L"L’application est désinstallée.", L"The application is uninstalled."};
inline constexpr Text kWiped{L"Toutes les données sont effacées.", L"All data is erased."};
inline constexpr Text kWipedNote{L"L’application repart dans son état d’origine.",
                                 L"The application starts over in its original state."};
inline constexpr Text kPartly{L"Tout n’a pas pu être supprimé.", L"Not everything could be deleted."};
inline constexpr Text kPartlyNote{L"Ces éléments sont sans doute ouverts dans un autre programme.",
                                  L"Another program is probably using these items."};
inline constexpr Text kVerified{L"Vérifié : il ne reste rien d’autre.", L"Checked: nothing else is left."};
inline constexpr Text kProgramStays{
    L"L’application est désinstallée, mais son fichier est encore utilisé. Vous pouvez le supprimer vous-même :",
    L"The application is uninstalled, but its file is still in use. You can delete it yourself:"};

// ---------------------------------------------------------------- Mises à jour
inline constexpr Text kInstalledMark{L"Installée", L"Installed"};
inline constexpr Text kUpdatesFooter{L"Historique intégré au programme, consultable hors ligne.",
                                     L"History built into the program, readable offline."};
inline constexpr Text kMonths[] = {{L"janvier", L"January"},   {L"février", L"February"}, {L"mars", L"March"},
                                   {L"avril", L"April"},       {L"mai", L"May"},          {L"juin", L"June"},
                                   {L"juillet", L"July"},      {L"août", L"August"},      {L"septembre", L"September"},
                                   {L"octobre", L"October"},   {L"novembre", L"November"}, {L"décembre", L"December"}};
inline constexpr Text kTopics[] = {{L"Nouveautés", L"New"},
                                   {L"Améliorations", L"Improvements"},
                                   {L"Corrections", L"Fixes"},
                                   {L"Performances", L"Performance"},
                                   {L"Interface", L"Interface"},
                                   {L"Sécurité et stabilité", L"Security and stability"},
                                   {L"Retiré ou remplacé", L"Removed or replaced"}};

// ---------------------------------------------------------------- Crédits
inline constexpr Text kVersion{L"Version ", L"Version "};
inline constexpr Text kAbout{L"Macro clavier pour Windows", L"Keyboard macro for Windows"};
inline constexpr Text kAboutOffline{L"Hors ligne, sans compte ni publicité", L"Offline, no account, no ads"};
inline constexpr Text kTechnologies{L"Technologies", L"Technologies"};
inline constexpr Text kRoleLanguage{L"Langage", L"Language"};
inline constexpr Text kRoleSystem{L"Fenêtre, clavier et souris", L"Window, keyboard and mouse"};
inline constexpr Text kRoleDrawing{L"Dessin et texte", L"Drawing and text"};
inline constexpr Text kRoleBuild{L"Compilation", L"Build"};
inline constexpr Text kRoleFont{L"Police, licence SIL OFL 1.1", L"Typeface, SIL OFL 1.1 licence"};
inline constexpr Text kOnlyWhereAllowed{
    L"N’utilisez les macros que là où le règlement du jeu ou du serveur les autorise explicitement.",
    L"Only use macros where the rules of the game or server explicitly allow them."};
inline constexpr Text kResponsibility{L"Vous êtes responsable de votre utilisation et de ses conséquences.",
                                      L"You are responsible for how you use them and for the consequences."};
inline constexpr Text kCopyright{L"© 2026 " IDENTITE_EDITEUR L". Tous droits réservés.",
                                 L"© 2026 " IDENTITE_EDITEUR L". All rights reserved."};
inline constexpr Text kLicenses{L"Licences des composants", L"Component licences"};
inline constexpr Text kBackToCredits{L"Retour aux crédits", L"Back to credits"};

// ---------------------------------------------------------------- Avertissement
inline constexpr Text kNoticeLead{
    L"L’utilisation de macros peut être interdite par le règlement de certains jeux et serveurs.",
    L"Macros may be forbidden by the rules of some games and servers."};
inline constexpr Text kNoticeBody{
    L"Chaque serveur, sur FiveM par exemple, peut appliquer ses propres restrictions et sanctions. "
    L"Il est de votre responsabilité de vérifier les règles applicables avant toute utilisation.",
    L"Each server, on FiveM for example, can set its own restrictions and penalties. "
    L"It is up to you to check which rules apply before any use."};
inline constexpr Text kNoticeHide{L"Ne plus afficher cet avertissement", L"Do not show this notice again"};
inline constexpr Text kNoticeAccept{L"J’ai compris", L"I understand"};
inline constexpr Text kNoticeWaiting{L"La macro reste hors service jusqu’à votre validation.",
                                     L"The macro stays off until you accept."};

// ---------------------------------------------------------------- navigation
// Nom affiché là où Windows en exige un : l'officiel s'il est choisi, sinon un libellé générique.
inline constexpr Text kAppTitle{identity::kNameFrench, identity::kNameEnglish};
inline constexpr Text kHome{L"Accueil", L"Home"};
inline constexpr Text kSettings{L"Paramètres", L"Settings"};
inline constexpr Text kUpdates{L"Mises à jour", L"Updates"};
inline constexpr Text kCredits{L"Crédits", L"Credits"};
inline constexpr Text kMenuHint{L"Menu", L"Menu"};
inline constexpr Text kToLight{L"Passer au thème clair", L"Switch to the light theme"};
inline constexpr Text kToDark{L"Passer au thème sombre", L"Switch to the dark theme"};
inline constexpr Text kMinimize{L"Réduire", L"Minimize"};
inline constexpr Text kClose{L"Fermer", L"Close"};

// ---------------------------------------------------------------- zone de notification
inline constexpr Text kOpenWindow{L"Ouvrir la fenêtre", L"Open the window"};
inline constexpr Text kQuit{L"Quitter", L"Quit"};
inline constexpr Text kSayArmed{L"Macro activée.", L"Macro turned on."};
inline constexpr Text kSayDisarmed{L"Macro désactivée.", L"Macro turned off."};
inline constexpr Text kSayProfile{L"Profil : ", L"Profile: "};
inline constexpr Text kSayStopped{L"Macro arrêtée : Windows refuse les touches simulées.",
                                  L"Macro stopped: Windows refuses the simulated keys."};

// ---------------------------------------------------------------- pannes au démarrage
inline constexpr Text kDisplayFailed{L"L’affichage n’a pas pu démarrer.", L"The display could not start."};
inline constexpr Text kInputFailed{L"Le clavier n’a pas pu être écouté.", L"The keyboard could not be listened to."};

}  // namespace text
