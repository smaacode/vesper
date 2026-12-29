# Rapport de tests

Version 3.1.0, 29 décembre 2026. Les essais plus anciens qui valent encore sont repris à la fin.

## Conditions

- PC Windows 11 64 bits, clavier AZERTY, écran à 100 %, GCC 14.2 (WinLibs, bibliothèque C « MSVCRT »).
- Une compilation d'essai (`-DAPP_ESSAI=ON`) range ses données dans un dossier à part. Elle partage tout le reste de son code avec la version normale.
- Pour ne rien taper dans la fenêtre active, la macro jouait F14, F15, F16 et F17, que Windows ignore, et F13 servait de touche de strafe. Un écouteur relevait les touches réellement reçues. Le trajet est le même que pour Z, Q, S et D.

## Tests automatisés

| Suite | Vérifications | Échecs |
| --- | --- | --- |
| Logique et réglages (`logique.exe`) | 607 | 0 |
| Dossier de données (`stockage.exe`) | 36 | 0 |
| Moteur de la macro (`moteur.exe`) | 108 | 0 |

`build.bat /test` les lance tous. Ceux du moteur utilisent un Windows simulé, qui accepte ou refuse les touches.

## La macro

| Essai | Résultat |
| --- | --- |
| 50 ms, départ sur la première touche, 19 touches | ordre exact ; 50,06 ms entre deux touches en moyenne, de 49,1 à 51,0 |
| 120 ms, départ sur la quatrième touche, sens inversé, 11 touches | ordre exact ; 120,11 ms en moyenne, de 119,0 à 122,5 |
| Relâchement de la touche de strafe | dernière touche relâchée 2 à 3 ms après ; jamais deux touches à la fois, aucune restée enfoncée |
| Touche de strafe tenue avant d'avoir validé l'avertissement | rien n'est joué ; la macro répond dès la validation |
| Arrêt d'urgence pendant que la macro joue | programme fermé en 7 ms, aucune touche restée enfoncée, réglages gardés, cache supprimé |

Le code qui joue la macro et écoute le clavier est identique à celui de la 3.0.0.

## L'interface

| Essai | Résultat |
| --- | --- |
| Premier lancement | avertissement affiché directement, puis accueil |
| Lancements suivants, avertissement masqué | accueil affiché directement, macro prête |
| Toutes les pages, en français et en sombre ; Crédits aussi en clair ; avertissement, accueil, Mises à jour et Crédits aussi en anglais | conformes |
| Notes de la 3.1.0 dans la page Mises à jour | conformes |
| Écran de chargement | anneau, logo qui rejoint la barre, puis accueil, en moins d'une seconde ; un clic le passe |
| Animations coupées dans Windows | pas d'écran de chargement ; fenêtre dessinée 20 fois sur 20 |

## Installer, désinstaller, remettre à zéro

L'état de Windows (dossiers, menu Démarrer, registre) a été relevé avant, puis comparé après.

| Essai | Résultat |
| --- | --- |
| Installer | trois éléments créés, ceux annoncés : programme, raccourci, inscription dans Windows |
| Copie installée | identique à l'original, ouverte à la place de l'autre |
| Désinstallation complète | question, compte rendu, puis aucun écart avec l'état de départ |
| Désinstallation standard silencieuse, application ouverte | application fermée, tout retiré, réglages gardés à l'octet près |
| Hard Reset | réglages et dossier supprimés, retour à l'avertissement |

## Le fichier

| Essai | Résultat |
| --- | --- |
| Deux compilations dans deux dossiers | exécutables identiques au bit près |
| Empreinte SHA-256 de `VesperV3.exe` | `c15b6fb341575eabf2482c09ee54f605930fd70477464aa4a8d3803552500fee` |
| Analyse par Microsoft Defender | rien signalé |
| DLL importées | ADVAPI32, KERNEL32, msvcrt, ole32, SHELL32, USER32 : aucune ne sert au réseau |
| Recherche de fonctions réseau, de secrets et de chemins du PC de compilation | aucun |

## Essais des versions précédentes

Le code concerné n'a pas changé depuis, sauf de petits retraits dans l'installation, essayée de nouveau en 3.1.0.

### Version 3.0.0

| Essai | Résultat |
| --- | --- |
| Touche de départ choisie sur l'accueil étendu, l'accueil compact et la page Clavier | conforme, à la souris et au clavier, en clair et en sombre, en français et en anglais ; le point rouge suit |
| Treize erreurs introduites exprès dans une copie du code | toutes détectées par les tests automatisés |
| Mise à jour d'une copie installée sous un autre nom de fichier | programme, raccourci et inscription remplacés, lancement avec Windows gardé |
| Mise à jour interrompue ou en échec | l'ancienne version reste entière ; un second essai réussit |
| Raccourci du même nom, posé par l'utilisateur vers un autre programme | laissé en place |
| Au repos, hors de l'écran | processeur 0 ms sur 10 s, mémoire 28,2 Mo |

### Version 2.2.1

| Essai | Résultat |
| --- | --- |
| Macro à 120, 50 et 20 ms, sens inversé trois fois pendant qu'elle joue | ordre exact dans les deux sens ; aucune touche sautée, jamais deux à la fois, aucune restée enfoncée |
| Temps entre deux touches, inversions comprises | 120,01 ms (de 119,3 à 121,0) ; 50,01 ms (de 49,5 à 50,4) ; 20,01 ms (de 19,4 à 20,6) |
| Passage à un profil de sens opposé pendant que la macro joue | le sens change à la touche suivante, sans arrêt |
| Page Clavier ouverte en pleine macro | « dans l'ordre » |

### Version 2.2.0

| Essai | Résultat |
| --- | --- |
| Test intégré, 120 ms | 8,3 touches/s, ± 0,2 ms, dans l'ordre |
| Dossier de réglages d'une 2.1.0 | renommé au premier lancement, fichier identique à l'octet près |
| Lancer avec Windows | inscription exacte ; la fenêtre s'ouvre réduite, sans prendre le premier plan |
| Remplacer une installation sous l'ancien identifiant | réglages repris, ancien programme, raccourci et inscription retirés, une seule entrée dans Windows |
| Lancement automatique que l'utilisateur avait coupé dans Windows | reste coupé après la reprise |

### Version 2.1.0, sous Wine 9

Essais automatisés, avec un clavier AZERTY puis QWERTY. Ils pilotent la vraie application à la souris et au clavier ; une fenêtre témoin relève les touches qu'un jeu recevrait.

| Essai | Résultat |
| --- | --- |
| Ordre et cadence à 20, 50, 120 et 300 ms | ordre exact, moyenne à 0,2 ms près, écart type de 1 à 2 ms |
| 150 appuis rapprochés, profil changé en pleine macro | aucune touche bloquée |
| Always On, Toggle, vitesse changée en pleine macro | conformes |
| Arrêt d'urgence, y compris interface figée | touches relâchées, programme fermé |
| Profils : créer, renommer, dupliquer, supprimer, importer, exporter, limite de seize | conformes |
| Conflits de touches, dans le profil et avec les autres | refusés, avec le nom du profil en cause |
| Clavier virtuel et test intégré | rôles appliqués, aucune touche ne sort de la fenêtre |
| Verrouillage de Windows, simulé par son message | macro en pause, puis reprise |
| Fichier étranger dans le dossier, réglages tenus par un autre programme | le premier est gardé, le second est signalé |
| Réglages et fichiers importés abîmés | valeurs remplacées sans plantage |
| Thèmes, langues, opacité, premier plan, accueil compact, clavier seul | conformes |
| Programme modifié d'un octet | signalé par la page Diagnostic |
| Affichage à 100, 125, 150, 175, 200 et 300 % | conforme |
| 100 tours de toutes les pages | mémoire de l'application constante |

Les tests de la logique avaient été passés avec les détecteurs d'erreurs mémoire, et 700 000 fichiers de réglages au hasard.

La version 2.0.0 ne démarrait pas sur un vrai Windows (erreur `0xc000007b`) : son en-tête annonçait Windows 10.0, ce que Windows refuse pour un programme compilé avec MinGW. C'est corrigé depuis la 2.0.1, et `tools/check.cmake` fait maintenant échouer la compilation si le défaut revient.

## Pas encore vérifié

- Windows 10 ;
- la macro dans un vrai jeu ;
- l'affichage des notifications et l'icône de la zone de notification ;
- la pause et le relâchement des touches au verrouillage de la session ou devant une invite administrateur : le traitement est testé, pas le signal envoyé par Windows ;
- le passage d'un écran à un autre d'échelle différente ;
- les animations complètes sur un PC où Windows ne les a pas coupées, au-delà de l'écran de chargement ;
- `signer.bat` avec un vrai certificat, et l'installation de WinLibs par `build.bat`.
