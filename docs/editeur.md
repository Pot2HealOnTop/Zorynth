# Éditeur

L'éditeur est un build à part du jeu (`make editor`, `bin/zorynth-editor`,
voir [architecture.md](architecture.md#code-de-debug)) : le build debug, plus
le define `ZORYNTH_EDITOR` et les sources de `src/editor/`. Il démarre sur la
scène `assets/editor/main.scene.yaml`, dont l'écran
`assets/editor/editor_screen.ui.yaml` contient les éditeurs.

Les éditeurs travaillent au niveau du YAML : ils modifient le fichier de
l'asset (`YamlDocument`, voir
[format-yaml.md](format-yaml.md#modifier-et-écrire-un-fichier)), l'écrivent
puis rechargent l'asset (`AssetManager::Reload`). Les commentaires des
fichiers réécrits sont perdus.

Les assets de `assets/editor/` utilisent les types de `src/editor/` : seul le
build éditeur les valide.

Une erreur récupérable (fichier illisible, YAML invalide, trop d'assets à
lister…) ne plante pas l'éditeur : elle s'affiche dans sa ligne de statut.
`Fatal` reste réservé aux bugs (par exemple une partie manquante dans le
layout de l'éditeur).

## Éditeur d'UI

`UIAssetEditor` (`src/editor/UIAssetEditor.h`) est le type racine de
`assets/editor/ui_asset_editor.ui.yaml`. Il retrouve ses parties par id
(`Fatal` si l'une manque) :

- `asset_list` (`UIScrollView`) : un bouton par UI asset du catalogue (hors
  `assets/editor/`), créé depuis `assets/ui/text_button.ui.yaml` ;
- `title` (`UIText`) : chemin de l'asset ouvert ;
- `status` (`UIText`) : dernier avertissement ou dernière erreur.

Au plus `MaxListedAssets` (32) assets sont listés ; au-delà, le statut le
signale. Cliquer un bouton ouvre l'asset (`Open(path)`) : son fichier est
chargé dans le `YamlDocument` de l'éditeur (`GetDocument()`, avec
`YamlDocument::TryLoad`), et son chemin s'affiche. Si le fichier ne peut pas
être lu, plus aucun asset n'est ouvert et l'erreur s'affiche dans le
statut.
