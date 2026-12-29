# Sécurité

Version 3.1.0, décembre 2026.

## Ce que fait l'application, et ce qu'elle ne fait pas

- **Elle ne se connecte à rien.** Elle ne contient aucune fonction réseau : ni compte, ni activation, ni recherche de mise à jour, ni télémétrie. Rien de ce que vous faites ne quitte le PC.
- Elle écoute le clavier, et la souris seulement si un raccourci l'utilise, pour reconnaître vos raccourcis. Les autres touches ne sont ni enregistrées, ni écrites. Le clavier virtuel montre les touches pressées pendant que sa page est ouverte, et n'en garde rien. Si une autre fenêtre est devant, il ne montre que celles qui ont un rôle.
- Elle n'ouvre pas le micro. L'animation de démarrage et les sons sont calculés.
- Elle ne demande jamais les droits administrateur. Elle ne s'installe et ne se lance avec Windows que si vous le demandez.
- Elle ne lit ni ne modifie aucun autre programme. Elle ne lit le presse-papiers que si vous collez un nom de profil.
- Elle ne contourne aucun antivirus, aucun anti-triche et aucune protection de Windows. Les frappes simulées portent la marque que Windows leur donne, et le rythme n'est pas maquillé.

## Données : tout ce que l'application crée

| Où | Quoi | Quand |
| --- | --- | --- |
| `%LOCALAPPDATA%\vesper\reglages.ini` | réglages et profils, en texte lisible | au premier changement |
| `%LOCALAPPDATA%\vesper\cache\journal.log` | pannes, avec leur date ; jamais une touche ni une saisie | si une panne survient |
| `%LOCALAPPDATA%\vesper\cache\*.tmp` | écriture en cours, pour ne jamais abîmer un fichier | une fraction de seconde |
| `%LOCALAPPDATA%\Programs\vesper\VesperV3.exe` | programme installé | « Installer » |
| menu Démarrer, `Vesper V3.lnk` | raccourci | « Installer » |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\vesper` | inscription dans « Applications installées » | « Installer » |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, valeur `vesper` | lancement avec Windows | « Lancer avec Windows » |
| `%TEMP%\vesper-retrait-*.exe` | copie qui efface le programme après sa fermeture, puis disparaît | fin d'une désinstallation |

Il n'y a rien d'autre : ni historique d'utilisation, ni statistique. Les fichiers que vous exportez vont où vous le choisissez et vous appartiennent : aucune désinstallation n'y touche.

**Versions 1.0.0 à 2.1.0.** Leur dossier de réglages, `%LOCALAPPDATA%\StrafeMacro`, est renommé au premier lancement, sans modifier les fichiers. Si l'une d'elles était installée, son programme, son raccourci et ses inscriptions sont remplacés quand vous installez la nouvelle.

### Suppression

La liste affichée avant une suppression est relevée sur le disque et dans le registre à ce moment-là. Après la suppression, l'application refait le relevé et classe chaque élément : supprimé, conservé, supprimé à la fermeture, ou impossible à supprimer.

- Un dossier n'est supprimé que s'il est vide. Un fichier à vous n'est donc jamais emporté.
- Un raccourci du même nom mais qui mène ailleurs est laissé en place.
- Un programme ne peut pas s'effacer pendant qu'il tourne. Une copie temporaire attend sa fermeture, vérifie que le fichier a exactement la même empreinte SHA-256 qu'elle, l'efface, puis Windows efface la copie. Elle ne peut rien supprimer d'autre.
- Si le programme est encore tenu par un autre après dix secondes, un message donne son emplacement.

**Ce que Windows note lui-même n'est pas touché** : journaux d'événements, Prefetch, historique de protection de Defender, état de l'icône dans la zone de notification, corbeille. Ces traces servent à Windows et à l'administrateur du PC. Une désinstallation, même complète, ou un Hard Reset ne cherche pas à les effacer.

## Audit du code

Relecture complète, analyse statique (cppcheck, clang-tidy et l'analyseur de Clang), tests avec AddressSanitizer et UndefinedBehaviorSanitizer, fichiers de réglages au hasard, comptage des blocs de mémoire en cours d'exécution. Fait pour la version 2.1.0. Pour les versions suivantes, 3.1.0 comprise, le code modifié a été relu et testé à part ; le détail est dans [docs/rapport-de-tests.md](docs/rapport-de-tests.md).

| Trouvé dans la version 1 | Risque | Correction |
| --- | --- | --- |
| `d2d1.dll`, `dwrite.dll`, `dwmapi.dll` et `winmm.dll` cherchées d'abord à côté de l'exécutable | un fichier piégé dans le dossier Téléchargements s'exécutait avec l'application | chargées depuis System32 uniquement ; vérifié avec quatre DLL pièges : la version 1 les charge, la version 2 non |
| Réglages transmis entre threads par une adresse dans un message | un autre programme pouvait faire planter l'application avec un faux message | passage par une copie protégée ; vérifié avec un faux message, qui fait planter la version 1 et pas la version 2 |
| `strafe=` laissé vide dans le fichier de réglages | la ligne suivante était lue comme un code de touche | valeur refusée ; couvert par un test |
| Mémoire épuisée ou erreur de la bibliothèque C++ | arrêt brutal sans relâcher les touches | les touches sont relâchées avant l'arrêt |
| Session verrouillée pendant que la macro joue | touche pouvant rester enfoncée au retour | relâchement contrôlé au retour ; traitement testé, signal de Windows à confirmer sur un vrai PC |
| F9 pressé avant d'avoir validé l'avertissement | macro active dès la validation en mode Toggle | ignoré tant que l'avertissement n'est pas validé |

Les fonctions qui lisent des données extérieures suivent ces règles :

| Donnée | Règle |
| --- | --- |
| Fichier `.strafe` importé | 64 Ko au plus, mêmes contrôles que les réglages : une valeur interdite ou en conflit est remplacée par celle d'origine. Il ne peut contenir ni commande ni chemin. |
| Message d'une seconde instance, ou d'un autre programme | il peut seulement afficher la fenêtre ou ouvrir la page Désinstallation, jamais supprimer |
| Option `/desinstaller /silencieux` | désinstallation standard : les réglages sont gardés. C'est la commande que Windows attend d'un programme installé. |
| Option `/retirer` | n'efface qu'un fichier identique au programme lui-même |

Aucun problème ouvert à ce jour. Les points qui n'ont pas pu être vérifiés sont dans [docs/rapport-de-tests.md](docs/rapport-de-tests.md), partie « Pas encore vérifié ».

## Protections de l'exécutable

| Protection | État | Pour vérifier |
| --- | --- | --- |
| Adresses aléatoires sur 64 bits (ASLR) | active | contrôlée à chaque compilation par `tools/check.cmake` |
| Données non exécutables (DEP) | active | contrôlée à chaque compilation par `tools/check.cmake` |
| Contrôle de la pile | active | `-fstack-protector-strong` dans `CMakeLists.txt` |
| Contrôle des tampons de la bibliothèque C | active | `_FORTIFY_SOURCE=2` dans `CMakeLists.txt` |
| Arrêt si le tas est corrompu | active | `sys::Harden` dans `app/System.cpp` |
| DLL depuis System32 seulement, jamais depuis le réseau | active | `app/System.cpp`, et liste des DLL importées contrôlée par `tools/check.cmake` |
| Symboles et chemins de compilation | absents | ils restent dans `build\VesperV3.exe.debug` |
| Secrets, clés, mots de passe | absents | recherche faite dans les sources et l'exécutable |
| Propriétés Windows | présentes | nom, copyright, version |
| Signature numérique | **à faire** | demande un certificat de signature de code |

**Non disponibles.** GCC ne produit ni Control Flow Guard ni l'indicateur CET de Windows : il faudrait compiler avec MSVC ou Clang.

**Écartées volontairement.** Bloquer les DLL qui ne viennent pas de Microsoft, ou interdire aux autres programmes d'observer l'application, gênerait les antivirus et les anti-triche. Ce n'est pas le rôle de cette application.

## Obtenir un programme de confiance

Les sources sont publiques, donc n'importe qui peut en distribuer une copie modifiée. Pour être sûr de ce que vous lancez :

- téléchargez-le seulement depuis la [page des versions](../../releases) de ce dépôt ;
- contrôlez son empreinte : `certutil -hashfile VesperV3.exe SHA256` doit afficher celle du [rapport de tests](docs/rapport-de-tests.md) ;
- ou compilez-le vous-même : avec les mêmes sources et le même compilateur, l'exécutable est identique au bit près.

Une empreinte publiée au même endroit que le fichier protège d'un téléchargement abîmé, pas d'un site piraté. Seule votre propre compilation protège des deux.
