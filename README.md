# Vesper V3

Macro clavier pour Windows 10 et 11 (64 bits). Elle joue **Z → Q → S → D** en boucle tant qu'une touche de votre choix est maintenue. Vous choisissez la touche par laquelle elle commence, et son sens. Un seul fichier `.exe` d'environ 800 Ko, sans dépendance. L'installation est facultative.

Elle fonctionne entièrement hors ligne : ni compte, ni code, ni connexion, ni publicité.

À réserver aux jeux et aux serveurs qui autorisent explicitement les macros.

![Accueil pendant que la macro joue, choix de la touche de départ sur le clavier virtuel, accueil en thème clair et liste des profils](docs/apercu.png)

| Pour | Lire |
| --- | --- |
| savoir ce que l'application écrit sur le PC, et ses protections | [SECURITE.md](SECURITE.md) |
| savoir ce qui a été essayé, et ce qui ne l'a pas été | [docs/rapport-de-tests.md](docs/rapport-de-tests.md) |
| savoir ce qui a changé d'une version à l'autre | [docs/changelog.md](docs/changelog.md) |

## Télécharger et utiliser

1. Téléchargez l'archive `.zip` de la [dernière version](../../releases/latest), puis extrayez-la.
2. Lancez `VesperV3.exe`. Il n'est pas signé : Windows SmartScreen peut demander une confirmation, voir « En cas de problème ».
3. Validez l'avertissement, puis appuyez sur la touche de strafe voulue : clavier, clic droit, molette ou bouton latéral de la souris.
4. Maintenez cette touche. La macro s'arrête dès que vous la relâchez.

Tout changement s'applique et s'enregistre aussitôt. Vous pouvez aussi compiler le programme vous-même, voir « Compiler ».

### Profils

Un profil garde la touche de strafe, les touches de déplacement, celle de départ et leur sens, le mode et la vitesse. Il peut y en avoir seize. Pour passer de l'un à l'autre : la liste de l'accueil, la page Profils, le menu de la zone de notification, ou un raccourci à choisir dans Touches.

« Exporter » enregistre le profil actif dans un fichier `.strafe`. Dans la fenêtre de Windows, le type « Tous les profils et réglages » enregistre tout. « Importer » ajoute un profil ; pour un fichier complet, une confirmation montre d'abord ce qui sera remplacé.

### Touches

| Réglage | Par défaut | Détail |
| --- | --- | --- |
| Touche de strafe | demandée au premier lancement | une seule touche |
| Déplacement | Z, Q, S, D | quatre touches du clavier, jouées l'une après l'autre |
| Touche de départ | Z | la touche que la macro joue en premier, voir ci-dessous |
| Sens | Z, Q, S, D | le bouton à flèche tournante, sur l'accueil et dans Touches, l'inverse : Z, D, S, Q. Possible pendant que la macro joue |
| Activer / désactiver | F9 | mode Toggle seulement, touche ou combinaison |
| Profil suivant | aucune | touche ou combinaison |
| Arrêt d'urgence | Fin | touche ou combinaison, par exemple Ctrl + Shift + F12 |
| Clavier | automatique | lettres AZERTY ou QWERTY ; la macro vise la position des touches, pas les lettres |

Une touche déjà prise est refusée, avec le nom du raccourci ou du profil qui l'utilise. Échap et les touches Windows sont toujours refusées.

**Touche de départ.** Un point rouge marque la touche par laquelle la macro commence à chaque lancement. Pour en changer :

- sur l'accueil, étendu ou compact, cliquez sur l'une des quatre touches de la séquence. Au clavier : Tab jusqu'à elles, puis une flèche ou Espace ;
- dans Paramètres, Clavier, cliquez sur une touche de déplacement, puis choisissez « Touche de départ ».

L'ordre des touches et le sens restent les mêmes. Partie de D, la macro joue D, Z, Q, S, ou D, S, Q, Z dans l'autre sens. Un changement fait pendant que la macro joue sert au lancement suivant.

**Clavier virtuel.** Chaque touche montre son rôle et s'enfonce à l'écran quand elle est pressée. Cliquez dessus pour lui donner un autre rôle. « Tester » joue la macro dans la fenêtre de l'application seulement, sans jeu, et affiche la fréquence et la régularité réelles. Le test s'arrête si une autre fenêtre passe devant.

**Arrêt d'urgence.** Il relâche les touches simulées, ferme le programme et supprime ses fichiers temporaires. Il ne touche à rien d'autre et ne cherche pas à masquer l'utilisation du programme.

### Interface et réglages avancés

- **Interface** : thème, langue (français ou anglais), intensité des animations, accueil étendu ou compact, opacité de 40 à 100 %, premier plan.
- **Zone de notification** : « Réduire » y range la fenêtre. Un clic sur l'icône la ramène, un clic droit ouvre un menu.
- **Lancer avec Windows** : désactivé par défaut. La fenêtre s'ouvre réduite.
- **Notifications** : activation, changement de profil, arrêt, son. Elles n'apparaissent que si la fenêtre n'est pas devant vous.
- **Diagnostic** : processeur, mémoire, fréquence de la macro. « Vérifier » compare le programme à son empreinte et relit les réglages.

En bas de chaque page, « Rétablir » remet cette seule catégorie à ses valeurs d'origine, après un second clic.

### Installer, désinstaller, remettre à zéro

L'application marche sans être installée. Paramètres, Avancé, « Installer » la copie dans votre compte Windows, sans droits administrateur, et l'ajoute au menu Démarrer et aux « Applications installées ».

| | Programme, raccourci, inscription | Lancement avec Windows, cache, journal, fichiers temporaires | Réglages et profils |
| --- | --- | --- | --- |
| Désinstallation standard | supprimés | supprimés | **gardés** |
| Désinstallation complète | supprimés | supprimés | supprimés |
| Hard Reset | **gardés** | supprimés | supprimés |

Avant chaque suppression, la liste exacte s'affiche et Annuler est le choix par défaut. Après, l'application vérifie ce qui reste et signale ce qui n'a pas pu partir. La case Hard Reset est décochée à chaque ouverture.

Un dossier où vous avez posé un fichier à vous n'est pas supprimé. Les désinstallations passent aussi par Windows : Paramètres, Applications installées.

### Mises à jour

La page liste toutes les versions. Un clic sur un numéro déploie ses notes, un second les referme. L'historique est dans l'exécutable : l'application ne cherche et ne télécharge rien elle-même.

Pour passer à une version plus récente, lancez-la : réglages et profils sont repris. Fermez d'abord l'ancienne : tant qu'elle est ouverte, c'est elle qui revient devant. Si l'application est installée, ouvrez Paramètres, Avancé : « Mettre à jour » remplace l'ancienne copie.

Les réglages des versions 1.0.0 à 2.1.0 sont repris. Ceux des versions 2.2.0 à 3.0.0 ne le sont pas, car l'identifiant technique a changé. Leurs fichiers `.strafe` exportés restent lisibles.

## Compiler

Double-cliquez sur `build.bat`. S'il ne trouve pas de compilateur, il propose d'installer WinLibs avec winget (gratuit, CMake compris). Le programme est dans `dist`, l'archive à publier dans `archive`.

```
build.bat          compile, prépare dist et l'archive
build.bat /test    lance aussi les tests et compile la fenêtre témoin
build.bat /q       n'attend pas une touche à la fin
```

Ou directement avec CMake 3.20 et MinGW-w64 dans le PATH :

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --target dist
```

Deux compilations des mêmes sources, avec le même compilateur, donnent le même exécutable au bit près. Le compilateur utilisé est noté dans `archive/*-outils.txt`.

**Essayer sans toucher à ses propres réglages.** Ajoutez `-DAPP_ESSAI=ON` : cette compilation range ses données dans le dossier donné par la variable d'environnement `MACRO_TEST_DONNEES`. Avec `MACRO_TEST_ANIMATIONS`, elle joue les animations même si Windows les coupe. Ne la distribuez pas.

## Changer le nom de l'application

Il est dans `config/identite.cmake`, à la ligne `APP_NOM`. Changez-le, puis recompilez : il apparaît dans la barre de l'application, la page Crédits, le titre de la fenêtre, la zone de notification, le menu Démarrer, « Applications installées » et les propriétés du fichier. Le nom du fichier `.exe` et de l'archive le suit. Ajoutez alors l'ancien nom de fichier à la ligne `APP_ANCIENS_FICHIERS` : c'est ainsi qu'une copie déjà installée est reconnue, puis remplacée.

Ne changez pas `APP_ID` : c'est lui, et non le nom, qui retrouve les réglages et l'installation d'une version à l'autre.

## Publier une nouvelle version

1. Ajoutez ses notes en haut de `assets/versions.txt`, en français et en anglais. Le format est expliqué en tête du fichier.
2. Mettez le même numéro et la date dans `CMakeLists.txt` (`project` et `RELEASE_DATE`). Si les deux numéros diffèrent, la compilation s'arrête.
3. Lancez `build.bat /test`, puis signez si vous avez un certificat.
4. Publiez l'archive et son empreinte SHA-256, téléchargez-la et essayez-la sur un PC.

Numérotation : 3.0.0 pour une refonte, 3.1.0 pour un changement de fonctionnement, 3.1.1 pour un petit ajout ou des corrections.

Le dossier `dist` contient tout ce qui doit être remis au public, et rien d'autre : l'exécutable, les deux fichiers de licence et `SHA256SUMS.txt`. Les symboles de débogage restent dans `build` (`VesperV3.exe.debug`).

**Signer.** L'exécutable n'est pas signé : il faut un certificat de signature de code. Une fois le certificat installé dans Windows :

```
tools\signer.bat EMPREINTE_DU_CERTIFICAT
```

Le script signe, horodate, vérifie la signature, puis refait les empreintes SHA-256 et l'archive. Un certificat affiche le nom de son titulaire dans les propriétés du fichier.

**Vérifier un fichier.** `certutil -hashfile VesperV3.exe SHA256` doit afficher l'empreinte publiée dans `SHA256SUMS.txt`. Si ce fichier est à côté du programme, la page Diagnostic fait la comparaison.

## Organisation du code

```
├─ build.bat               compilation en un double-clic
├─ CMakeLists.txt          compilation, protections, dossier dist
├─ SECURITE.md             données, audit, protections et leurs limites
├─ LICENSE.txt             droits d'auteur
├─ LICENCES-TIERCES.txt    licences des composants, aussi intégrées à l'exécutable
├─ config/identite.cmake   nom, éditeur, identifiant technique : seul endroit où changer le nom
├─ app/
│  ├─ main.cpp             ligne de commande, instance unique, filet en cas de plantage
│  ├─ App                  relie les réglages, la macro, l'interface et l'installation
│  ├─ Config.h             touches et délais par défaut, limites
│  ├─ Settings             profils, préférences, règles de conflit, import et export
│  ├─ Storage              fichiers de l'application
│  ├─ Setup                installation, lancement avec Windows, inventaire et suppression
│  ├─ Tray                 zone de notification, notifications, sons
│  ├─ Integrity            empreinte et signature du programme
│  ├─ Diagnostics          processeur et mémoire
│  ├─ History              lecture de assets/versions.txt
│  ├─ Language.h           textes en plusieurs langues
│  ├─ Identity.h, Compat.h nom et identifiants ; ceux des anciennes versions, jamais affichés
│  └─ System, Com.h        protections du processus, DLL de Windows, fichiers, presse-papiers
├─ input/
│  ├─ Key, KeyNames        touches, rôles et noms affichés
│  ├─ InputThread          écoute du clavier et de la souris, pauses, arrêt d'urgence
│  ├─ MacroEngine          exécution de la séquence, depuis la touche choisie, dans un sens ou dans l'autre
│  └─ Cadence.h, Order.h   fréquence, régularité et ordre, mesurés sur les touches reçues
├─ ui/
│  ├─ Window               fenêtre, focus, taille, cadence d'affichage
│  ├─ Navigation           barre, menu, passage d'une page à l'autre
│  ├─ View.h               ce que partagent toutes les pages
│  ├─ MainView, CompactView, StatusLine    accueil, dans ses deux tailles
│  ├─ SettingsView, settings/              paramètres, une page par section
│  ├─ UpdatesView          historique des versions
│  ├─ ConfirmView          récapitulatif avant une suppression, et compte rendu
│  ├─ CreditsView, NoticeView, SplashView  crédits, avertissement, chargement
│  ├─ ShortcutRow, DirectionButton         saisie d'une touche et sens de la macro, communs à plusieurs pages
│  ├─ Widgets, Popup       touches de la séquence, boutons, listes, champs, menus déroulants
│  ├─ Canvas               dessin et texte
│  ├─ Theme.h, Motion.h    couleurs, dimensions, textes ; durées et courbes
│  ├─ Strings.h            tous les textes, en français et en anglais
│  └─ Icons.h              icônes vectorielles
├─ assets/                 icône d'origine, polices, notes de version
├─ res/                    manifeste, propriétés et ressources Windows
├─ tests/                  tests de la logique, du dossier de données et du moteur, fenêtre témoin
└─ tools/                  contrôle de l'exécutable, dossier dist, empreintes, signature, archive
```

## Modifier

| Pour changer | Fichier |
| --- | --- |
| le nom, l'éditeur, le nom du fichier | `config/identite.cmake` |
| les touches, les délais et les raccourcis par défaut | `app/Config.h` |
| les couleurs, les dimensions, les tailles de texte | `ui/Theme.h` |
| la vitesse et la durée des animations | `ui/Motion.h` |
| les textes | `ui/Strings.h` |
| l'historique affiché | `assets/versions.txt` |

Pour ajouter une langue, ajoutez un champ à `text::Text` dans `app/Language.h` : le compilateur signale alors chaque texte à traduire.

Le logo est tracé par `Canvas::Logo`, d'après la géométrie de `assets/app.ico`, pour rester net à toutes les tailles. Il garde ses couleurs d'origine dans les deux thèmes.

## Comment ça marche

Trois threads séparés : l'interface, l'écoute du clavier et la macro. L'arrêt d'urgence est traité par l'écoute du clavier, donc il fonctionne même si l'interface est figée.

**Au lancement.** L'application est prête avant même la fin de l'écran de chargement. Un clic ou une touche le passe, et il n'est pas affiché si les animations sont réduites ou coupées.

**La macro.** À chaque pas, le relâchement de la touche précédente et l'appui sur la suivante partent dans le même envoi. Inverser le sens ne change que le choix de la touche suivante : la macro n'est ni arrêtée, ni relancée, ni retardée. La touche de départ n'est lue qu'au lancement de la séquence. À l'arrêt, toutes les touches simulées sont relâchées et celles que vous tenez réellement vous sont rendues.

Elle se met en pause pendant le verrouillage de Windows et pendant que vous écrivez un nom dans l'application. Elle s'arrête d'elle-même si Windows refuse trois envois de suite.

Windows marque les frappes envoyées par un programme comme simulées. L'application ne le cache pas : un anti-triche peut les reconnaître.

**Affichage.** Rien n'est dessiné tant que rien ne bouge, ni quand la fenêtre est réduite ou cachée. Direct2D est utilisé en rendu logiciel, pour ne pas charger le pilote graphique dans le programme et laisser la carte graphique au jeu. Quand une autre fenêtre est au premier plan, l'animation de la macro est limitée à 30 images par seconde.

## Vérifié

Version 3.1.0, sur un PC Windows 11. Le détail, les mesures et ce qui reste à contrôler sont dans [docs/rapport-de-tests.md](docs/rapport-de-tests.md).

| Essai | Résultat |
| --- | --- |
| Tests automatisés : logique, dossier de données, moteur | 751 vérifications, aucun échec |
| Macro jouée avec de vraies touches, à 50 et 120 ms, dans les deux sens | ordre exact, aucune touche restée enfoncée |
| Arrêt d'urgence pendant que la macro joue | programme fermé en 7 ms |
| Installation, puis désinstallation complète | Windows revenu à l'état de départ |
| Recherche de fonctions réseau dans l'exécutable | aucune |

Pour contrôler la macro chez vous, `build.bat /test` produit `build\tests\temoin.exe`, une fenêtre qui affiche l'ordre, la cadence et les touches restées enfoncées.

## Limites connues

- **Windows 10** n'arrondit pas les fenêtres : celle de l'application y garde des coins droits.
- **Lecteurs d'écran** : l'interface se pilote au clavier, mais elle n'est pas décrite aux lecteurs d'écran.
- **Souris à très haute fréquence** : si un raccourci utilise un bouton de souris, chaque mouvement de la souris réveille l'application. Un raccourci clavier évite ce coût.
- **Programme non installé** : Windows ne peut pas le désinstaller depuis ses paramètres. La page Désinstallation de l'application le fait, et supprime alors le fichier que vous avez lancé.

## En cas de problème

- **Rien ne se passe dans le jeu** : si le jeu tourne en administrateur, Windows bloque les frappes d'un programme qui ne l'est pas, sans le lui dire. Lancez les deux avec les mêmes droits.
- **La macro écrit « zqsd » dans une autre fenêtre** : en mode Always On, elle agit partout où la touche est maintenue. Passez en mode Toggle pour la couper hors du jeu.
- **Windows propose les touches rémanentes** : c'est le raccourci des cinq appuis sur Shift. Il se désactive dans Paramètres, Accessibilité, Clavier.
- **Lancer avec Windows ne fait rien** : Windows permet de couper ce lancement dans Paramètres, Applications, Démarrage. La page Avancé le signale.
- **L'antivirus réagit** : un programme récent, non signé, qui écoute le clavier et envoie des frappes ressemble à un logiciel malveillant pour une analyse automatique. Compilez-le vous-même ou vérifiez l'empreinte SHA-256, puis signalez le fichier à l'éditeur de l'antivirus. Pour Windows Defender : [formulaire de Microsoft](https://www.microsoft.com/wdsi/filesubmission). Ne désactivez pas l'antivirus et n'essayez pas de contourner l'alerte.
- **« Windows a protégé votre ordinateur »** : c'est SmartScreen, qui ne connaît pas encore le fichier. Ce n'est pas une détection de virus. Contrôlez l'empreinte du fichier avant de continuer, voir la fin de [SECURITE.md](SECURITE.md). La question peut revenir une fois après l'installation : la copie installée garde la marque « venu d'Internet ».

## Licence

© 2026 Vesper V3. Tous droits réservés, voir [LICENSE.txt](LICENSE.txt). Le code est publié pour être lu : le copier, le modifier ou le redistribuer demande une autorisation.

La police Schibsted Grotesk est sous licence SIL Open Font License 1.1. Les autres composants sont décrits dans [LICENCES-TIERCES.txt](LICENCES-TIERCES.txt), lisible aussi dans l'application, page Crédits.
