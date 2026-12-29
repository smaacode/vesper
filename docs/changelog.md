# Journal des changements

Dernière version : 3.1.0, 29 décembre 2026.

## 3.1.0, décembre 2026

### Pour l'utilisateur

**Changé**
- L'application s'ouvre directement et fonctionne entièrement hors ligne : ni compte, ni code, ni connexion.
- L'écran de chargement ne dure plus que le temps de son animation. Un clic ou une touche le passe. Il n'est pas affiché si les animations sont réduites ou coupées.
- La page Crédits ne contient plus de lien.

Les réglages des versions 1.0.0 à 2.1.0 sont repris. Ceux des versions 2.2.0 à 3.0.0 ne le sont pas, car l'identifiant technique a changé. Leurs fichiers `.strafe` exportés restent lisibles.

### Dans le code

- Plus aucun code réseau : la liste des DLL importées et l'exécutable n'en contiennent plus trace. Le fichier passe de 868 à 804 Ko.
- `config/identite.cmake` : l'identifiant technique est `vesper`.
- `ui/SplashView` : durée fixe, sortie commencée par un clic ou une touche.
- `-DAPP_ESSAI=ON` : compilation d'essai, qui range ses données dans un dossier à part.
- `tests/StorageTests.cpp` : tests du dossier de données (36 vérifications). Avec la logique (607) et le moteur (108), le total est de 751.

Inchangés : le code qui joue la macro et écoute le clavier, identique à celui de la 3.0.0 au bit près, le logo, l'icône, les couleurs et tous les réglages.

## 3.0.0, décembre 2026

### Pour l'utilisateur

**Ajouté**
- Touche de départ : la macro peut commencer par n'importe laquelle de ses quatre touches. Partie de D, elle joue D Z Q S, ou D S Q Z dans l'autre sens. L'ordre des touches et le sens ne changent pas.
- Elle se choisit sur l'accueil, étendu ou compact, d'un clic sur une touche de la séquence. Au clavier : Tab jusqu'aux touches, puis une flèche ou Espace.
- Elle se choisit aussi dans Paramètres, Clavier : un clic sur une touche de déplacement, puis « Touche de départ ».
- Un point rouge la marque aux deux endroits. Elle est propre à chaque profil, enregistrée, exportée et importée avec lui. La page Profils la rappelle quand ce n'est pas la première.
- Changée pendant que la macro joue, elle sert au lancement suivant. L'exécution en cours n'est ni arrêtée ni décalée.

**Changé**
- L'application porte son nom, Vesper V3 : dans sa barre, la page Crédits, le titre de la fenêtre, la zone de notification, le menu Démarrer, « Applications installées » et les propriétés du fichier.
- Le fichier s'appelle `VesperV3.exe`.

Sans choix de votre part, la macro part de Z, comme avant.

### Dans le code

- `MacroEngine::SetFirst` : un rang, lu une seule fois au lancement de la séquence. `Origin()` donne celui de la dernière exécution, et le contrôle de l'ordre (`input/Order.h`) part de lui.
- `ui/Widgets` : `SequencePad` réunit les quatre touches en un seul composant, qui montre ce que la macro envoie et choisit la touche de départ. Il remplace les témoins `SequenceKey`.
- `ui/Navigation` : une bulle d'aide peut désigner une partie d'un composant. Sur l'accueil étendu, elle aurait caché la touche Z : la ligne d'aide décrit alors la touche sous le pointeur.
- Fichier de réglages : une ligne `depart=1` à `depart=4` par profil. Une version plus ancienne ignore la ligne et part de la première touche.
- `config/identite.cmake` : `APP_ANCIENS_FICHIERS` donne les noms de fichier des versions précédentes, pour reconnaître leur copie installée.
- `app/Setup` : l'ancien exécutable et l'ancien raccourci ne partent qu'une fois la nouvelle copie en place et inscrite. Une mise à jour qui échoue laisse donc l'ancienne version entière.

## 2.2.1, décembre 2026

### Pour l'utilisateur

**Ajouté**
- Bouton à flèche tournante qui inverse le sens de la macro : Z Q S D devient Z D S Q. La première touche reste la même. Il est sur l'accueil, étendu ou compact, et dans Paramètres, Touches.
- La flèche tourne dans le sens joué. La bulle d'aide donne l'ordre qu'un clic ferait jouer.
- Le sens peut changer pendant que la macro joue, sans l'arrêter ni la ralentir. Il est propre à chaque profil, enregistré, exporté et importé avec lui.

**Corrigé**
- « Ordre incorrect » s'affichait à tort quand la page Clavier était ouverte pendant que la macro jouait.
- Sur l'accueil, un long raccourci d'arrêt d'urgence recouvrait le rappel du règlement.
- Une note de la page Touches était coupée en anglais.

### Dans le code

- `config::NextMove` donne la touche suivante dans un sens ou dans l'autre. Le moteur, le test intégré et les bulles d'aide s'en servent : ils ne peuvent pas diverger.
- `MacroEngine::SetReversed` : un réglage lu à chaque pas. L'ordre des touches en mémoire ne change pas, donc ni les arrêts, ni les touches rendues à l'utilisateur ne sont concernés.
- `input/Order.h` : contrôle de l'ordre des touches reçues, séparé de l'écoute du clavier pour être testé seul. Il tolère une touche déjà partie dans l'ancien sens au moment du changement.
- `ui/DirectionButton` : le bouton, partagé par les trois pages. Les bulles d'aide, jusqu'ici réservées à la barre du haut, marchent maintenant pour tout composant.
- Fichier de réglages : une ligne `inverse=0` ou `inverse=1` par profil. Une version plus ancienne ignore la ligne et joue dans le sens d'origine.

## 2.2.0, décembre 2026

### Pour l'utilisateur

**Changé**
- Nouvel écran de chargement : le logo au centre d'un anneau de points parcouru par une lumière, en clair et en sombre.
- Réglages, profils, installation et lancement avec Windows des versions précédentes repris automatiquement. Les fichiers `.strafe` déjà exportés restent lisibles.

**Corrigé**
- Le changement de thème ne s'appliquait pas quand les animations étaient coupées dans Windows.
- Un texte était tronqué dans la page Interface, dans le même cas.

### Dans le code

- `config/identite.cmake` : nom, éditeur, nom du fichier et identifiants réunis en un seul endroit.
- `app/Compat.h` : les identifiants des anciennes versions, réunis et commentés.
- `app/Storage`, `app/Setup` : reprise de l'ancien dossier et de l'ancienne installation.
- `build.bat` produit aussi l'archive à publier, son empreinte et la trace du compilateur. `signer.bat` refait l'archive après la signature.

## Versions précédentes

Les notes des versions 1.0.0 à 2.1.0 sont dans l'application, page Mises à jour, et dans [assets/versions.txt](../assets/versions.txt).
