# ============================================================================================
#  IDENTITÉ DE L'APPLICATION
#  Seul fichier à modifier pour donner un autre nom à l'application : interface, fenêtre, zone de
#  notification, menu Démarrer, « Applications installées », propriétés de l'exécutable et nom du
#  fichier distribué en dépendent.
# ============================================================================================

# Nom de l'application. Vide, elle n'affiche aucun nom (le logo seul dans sa barre) et utilise les
# libellés génériques ci-dessous là où Windows exige un nom.
set(APP_NOM "Vesper V3")

# Libellés génériques, utilisés tant que APP_NOM est vide.
set(APP_LIBELLE_FR "Macro clavier")
set(APP_LIBELLE_EN "Keyboard macro")

# Nom du fichier exécutable distribué, sans « .exe » : lettres, chiffres, « - », « _ » ou « . ».
# Vide : tiré de APP_NOM (« Vesper V3 » donne « VesperV3 »), ou « macro-clavier » sans nom.
set(APP_FICHIER "")

# Noms de fichier portés par l'exécutable dans des versions précédentes, sous le même identifiant, sans
# « .exe » et séparés par des points-virgules : leur copie installée est alors reconnue, puis remplacée
# par une mise à jour ou retirée par la désinstallation. Aucun pour l'instant.
set(APP_ANCIENS_FICHIERS "")

# Éditeur, affiché dans les mentions légales, les propriétés de l'exécutable et « Applications installées ».
set(APP_EDITEUR "Vesper V3")

# Identifiant technique : dossier des réglages (%LOCALAPPDATA%), dossier d'installation et
# inscriptions dans Windows. Il ne change PAS avec le nom : c'est lui qui retrouve les réglages et
# l'installation d'une version à l'autre. S'il devait changer, ajoutez l'ancienne valeur en tête de
# APP_ANCIENS_IDS : réglages, installation et lancement avec Windows seront repris automatiquement.
set(APP_ID "vesper")

# Identifiants des versions précédentes, séparés par des points-virgules. « StrafeMacro » est celui
# des versions 1.0.0 à 2.1.0 : il n'est jamais affiché, il sert uniquement à reprendre leurs réglages
# et à retirer proprement ce qu'elles ont installé.
set(APP_ANCIENS_IDS "StrafeMacro")
