# Éditeur

L'éditeur est un build à part du jeu (`make editor`, `bin/zorynth-editor`,
voir [architecture.md](architecture.md#code-de-debug)) : le build debug, plus
le define `ZORYNTH_EDITOR` et les sources de `src/editor/`. Il démarre sur la
scène `assets/editor/main.scene.yaml`, dont l'écran
`assets/editor/editor_screen.ui.yaml` contient les éditeurs. Sa fenêtre fait
1600 × 900 (800 × 800 pour le jeu).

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
layout de l'éditeur). Si un `Fatal` arrive avec des modifications non
sauvegardées, l'éditeur (un `FatalListener`) écrit le document à côté du
fichier, avec l'extension `.backup` (`assets/ui/x.ui.yaml.backup`), sans
toucher au fichier : il suffit de le renommer pour récupérer le travail. Les
`.backup` sont ignorés par git et par le catalogue.

## Éditeur d'UI

`UIAssetEditor` (`src/editor/UIAssetEditor.h`) est le type racine de
`assets/editor/ui_asset_editor.ui.yaml`. Il retrouve ses parties par id
(`Fatal` si l'une manque) :

- `new_asset_name` (`UITextField`), `new_screen` et `new_element`
  (`UIButton`) : créent un UI asset nommé d'après le champ (minuscules,
  chiffres et `_`), écran dans `assets/screens/<nom>.ui.yaml` (`children:
  {}`) ou élément dans `assets/ui/<nom>.ui.yaml` (`type: UIElement`), puis
  l'ouvrent (`CreateScreen(nom)`, `CreateElement(nom)`). Un nom invalide ou un
  fichier existant est refusé dans le statut. Le fichier est enregistré dans
  le catalogue à l'exécution (`AssetManager::RegisterFile`) : pas besoin de
  rebuild pour l'aperçu, et au lancement suivant l'éditeur liste aussi les
  UI assets absents du catalogue ;
- `search` (`UITextField`) : filtre la liste à chaque frappe, par sous-chaîne
  du chemin, sans tenir compte de la casse ;
- `asset_list` (`UIScrollView`) : un bouton par UI asset du catalogue (hors
  `assets/editor/`), créé depuis `assets/editor/editor_button.ui.yaml` ;
- `title` (`UIText`) : chemin de l'asset ouvert ;
- `status` (`UIText`) : dernier avertissement ou dernière erreur ;
- `tree` (`UITreeView`) : arbre des éléments de l'asset ouvert ;
- `preview` (`UIElement`, `clip_children`) : aperçu de l'asset ouvert ;
- `inspector` (`UIInspector`) : champs de l'élément sélectionné dans l'arbre ;
- `save` (`UIButton`) : sauvegarde l'asset ouvert ;
- `element_tools` : `child_id` et `child_type` (`UITextField`), puis
  `add_child` et `remove_element` (`UIButton`), au-dessus de l'inspecteur.
  `AddChildElement(id, type)` ajoute sous `children:` de l'élément
  sélectionné (créé au besoin) un enfant `{type: …}` ; le type est une
  classe d'élément enregistrée ou le chemin d'un UI asset, l'id est en
  minuscules, chiffres et `_`. `RemoveSelectedElement()` retire l'élément
  sélectionné de son parent (pas la racine). Les deux sauvegardent tout de
  suite (avec les autres modifications en cours) pour mettre l'aperçu à jour :
  un ajout refusé par la validation est retiré du document, une suppression
  refusée relit le fichier. Après un ajout, le nouvel élément est
  sélectionné ;
- `sidebar_splitter`, `inspector_splitter` et `list_splitter`
  (`UISplitter`) : redimensionnent la barre latérale, l'inspecteur et le
  partage liste / arbre. À chaque `Update`, l'éditeur ajoute leurs
  décalages aux positions et tailles d'origine (lues au lancement) des
  parties voisines ; l'aperçu garde au moins `MinPreviewWidth` (160) en
  repoussant les séparateurs. Les tailles ne durent que la session.

Les textes de l'éditeur utilisent Roboto (`roboto_regular.ttf`, titre en
`roboto_bold.ttf`), plus lisible qu'Alagard pour des chemins et des valeurs.
Les boutons héritent de `assets/ui/text_button.ui.yaml` via
`assets/editor/editor_button.ui.yaml`, qui ne change que la police du label.

Les listes d'assets (`EditorAssetList`, une `UIVirtualList`, voir
[ui.md](ui.md#liste-virtualisée)) acceptent au plus
`EditorAssetList::MaxAssets` (512) assets ; au-delà, le statut le signale. Cliquer un bouton ouvre l'asset (`Open(path)`) : son fichier est
chargé dans le `YamlDocument` de l'éditeur (`GetDocument()`, avec
`YamlDocument::TryLoad`), et son chemin s'affiche. Si le fichier ne peut pas
être lu, plus aucun asset n'est ouvert et l'erreur s'affiche dans le
statut.

L'arbre suit le fichier, pas l'asset fusionné : le nœud `racine` est le
mapping racine, puis un nœud par entrée de `children`, récursivement,
libellé `id (type)` (sans type pour une surcharge d'instance). Il est
reconstruit à chaque ouverture. `GetSelectedMapping()` renvoie le mapping
YAML du nœud sélectionné (invalide sans sélection). Un `children` qui n'est
pas un mapping, ou trop d'éléments (`MaxTreeNodes`, 256, ou plus que ce qu'un
nœud peut contenir), est signalé dans le statut et l'arbre est tronqué.

L'aperçu est une vraie instance de l'asset, mise à jour à chaque frame (data
sources, commandes `update` comprises) : un UI asset avec un type racine est
instancié (`Instantiate`), un écran est appliqué à un `UIScreen`. Il est
inerte (`SetInteractive(false)`) : ni focus, ni clic, donc aucune commande
`on_press` exécutée. Il est remplacé à chaque ouverture.

Sélectionner un nœud de l'arbre l'inspecte : l'élément correspondant de
l'aperçu est retrouvé par ses ids (à partir de la racine de l'aperçu, un
niveau par nœud), ses champs sont relevés avec `FieldNameCollector` sur son
`Describe`, et l'inspecteur édite le mapping YAML du nœud (voir
[ui.md](ui.md#inspecteur)). Une surcharge d'instance sans `type` est donc
inspectée avec les champs de l'élément qu'elle surcharge. Les modifications
vont dans le document de l'éditeur (statut « Modifié, non sauvegardé »).

`Save()` (bouton `save`) écrit le document dans le fichier de l'asset, puis
valide tous les assets en lançant le binaire de l'éditeur avec `--validate`
dans un processus à part : les `Fatal` des chargeurs restent dans ce
processus. Ainsi, les assets qui utilisent celui-ci sont vérifiés aussi.

- Validation échouée : l'ancien contenu du fichier est remis, le message du
  validateur (fichier, ligne, colonne) s'affiche dans le statut, et les
  modifications restent dans l'éditeur pour être corrigées.
- Validation réussie : l'asset est rechargé (`AssetManager::Reload`), puis
  rouvert (document relu, aperçu et arbre reconstruits, même nœud
  sélectionné). Les autres assets qui l'utilisent ne sont pas rechargés.

Ouvrir un autre asset avec des modifications non sauvegardées demande un
second clic pour les abandonner.
