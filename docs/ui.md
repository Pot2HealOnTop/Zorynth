# UI

L'UI est un arbre d'éléments séparé du `World` (`src/ui/`). Elle n'utilise ni
entités ni components.

## UIElement

`UIElement` (`src/ui/UIElement.h`) est un `ZObject` et un `sf::Drawable`.

- Arbre : chaque élément a un parent et jusqu'à `UIElement::MaxChildren`
  enfants. `AddChild<T>()` crée l'enfant dans le registre du parent et
  renvoie un `Handle<T>` ; le parent possède ses enfants.
- Nom : `SetName` / `GetName` (vide par défaut ; un élément créé par un UI
  asset prend son id). `FindChild<T>(nom)` cherche parmi les descendants,
  en profondeur dans l'ordre de l'arbre : handle invalide si aucun n'a ce
  nom, `Fatal` si l'élément trouvé n'est pas un `T`.
- Racine d'asset : l'élément sur lequel un UI asset est appliqué
  (`IsAssetRoot()`, posé par `UIAsset::ApplyTo`). Les ids d'un asset ne
  valent qu'à l'intérieur : `FindChild` ne descend pas dans une autre racine
  d'asset (il peut la trouver par son nom, pas ses enfants), et
  `FindAssetRoot()` remonte à la plus proche racine d'asset parmi l'élément
  et ses ancêtres (la racine de l'arbre sinon).
- Découpe : avec `clip_children: true` (`SetClippingChildren`), les enfants
  ne sont dessinés que dans le rectangle de l'élément (scissor de la vue
  SFML, combiné avec celui d'un ancêtre qui découpe aussi). Un point hors
  de ce rectangle ne touche pas les enfants (`IsPointUnclipped`) : ni clic ni
  survol. L'élément lui-même n'est pas découpé.
- Interaction : `SetInteractive(false)` rend l'élément et ses descendants
  inertes pour l'utilisateur (ni focus, ni clic, ni molette) ; ils restent
  dessinés et mis à jour (aperçu de l'éditeur, par exemple).
- Retrait : `RemoveChild(child)` ou `Destroy()` sont différés au début du
  prochain `Update` du parent, qui nettoie puis détruit l'enfant.
- Cycle de vie : `Initialize`, `Update` et `CleanUp` sont récursifs. Un enfant
  ajouté en cours de route est initialisé au prochain `Update` de son parent.
  Pour du comportement propre, surcharger `OnInitialize`, `OnUpdate` et
  `OnCleanUp`. `SetUpdateEnabled(false)` suspend l'`Update` de l'élément et de
  ses descendants (retraits différés compris) ; ils restent dessinés.
- Commandes de cycle de vie : les champs `init`, `update` et `cleanup`
  (appel ou liste d'appels, voir [Commandes](#commandes)) se lient à
  l'`Initialize`. `init` s'exécute une fois l'élément et ses enfants
  initialisés (donc après les `init` des enfants), `update` après l'`Update`
  des enfants, à chaque frame, et `cleanup` au début du `CleanUp`, avant les
  enfants. Une liste n'est créée que si son champ est présent.

```yaml
counter:
  type: UIElement
  init: {command: add, params: [{source: demo.count}, 1]}
```
- Dessin : surcharger `DrawSelf` (`DrawClipped(cible, états, rectangle,
  dessin)` dessine découpé à un rectangle, en plus des découpes en cours). L'élément se dessine puis dessine ses
  enfants dans l'ordre, puis `DrawOverlay` (par-dessus ses enfants, hors de
  leur découpe) ; un élément invisible (`SetVisible(false)`) ne dessine ni
  lui ni ses enfants.
- Auto-enregistrement : chaque type d'élément s'enregistre depuis son propre
  `.cpp`, en une ligne, pour être créé par nom plus tard :

```cpp
REGISTER_UI_ELEMENT(MyElement);
```

La macro (`src/ui/UIElementType.h`) enregistre la classe sous son nom.

`Describe(FieldVisitor &)` décrit les champs de l'élément, comme pour les
components (voir [format-yaml.md](format-yaml.md)). Un arbre d'éléments peut
être décrit en YAML dans un UI asset (voir
[assets.md](assets.md#ui-assets-uiyaml)).

## Conteneurs

`VerticalContainer` (haut → bas) et `HorizontalContainer` (gauche → droite)
(`src/ui/UIContainer.h`) empilent leurs enfants visibles dans l'ordre d'ajout.
Ils partagent la base `UIContainer` et deux champs :

- `padding` : marge intérieure entre le bord du conteneur et les enfants ;
- `spacing` : écart entre deux enfants consécutifs.

Chaque enfant reçoit un emplacement : sur l'axe d'empilement, sa propre taille
(`GetSize()`) ; sur l'autre axe, toute la taille intérieure du conteneur
(taille moins deux fois le padding). Ancres, pivot et position de l'enfant sont
ignorés ; ses propres enfants sont mis en page dans cet emplacement. Un enfant
invisible ne prend pas de place.

Pour écrire un autre conteneur, surcharger `LayoutChildren()` et placer chaque
enfant avec `PlaceChild(index, rect)`.

### Vue défilante

`UIScrollView` (`src/ui/UIScrollView.h`) est un `VerticalContainer` qui
découpe ses enfants (`clip_children` vrai par défaut) et les fait défiler
quand leur hauteur totale (`GetContentHeight()`, padding compris) dépasse la
sienne :

- la molette (action `Wheel`) au-dessus de la vue la fait défiler de
  `scroll_step` (32 par défaut) par cran. `UIRoot` donne la molette à
  l'élément le plus profond sous la souris qui la prend (hook `OnScroll`) :
  une vue dont le contenu tient ne la prend pas, elle passe à la vue
  parente ;
- quand le focus arrive sur un de ses descendants (navigation au clavier ou
  par code), la vue défile juste assez pour le montrer entièrement, marges
  comprises ;
- par code : `ScrollTo(décalage)`, `ScrollBy(delta)`, `GetScroll()` ; le
  décalage reste entre 0 et la hauteur du contenu moins celle de la vue ;
- quand le contenu dépasse (`HasVerticalOverflow()`), une barre de
  défilement est dessinée sur le bord droit, par-dessus les enfants, qui sont
  placés à côté (largeur réduite de `scrollbar_width`, 8 par défaut, 0 pour
  ne pas en avoir). Sa poignée a une longueur proportionnelle à la part
  visible (au moins `MinThumbLength`, 16) ; la faire glisser fait défiler, et
  cliquer ailleurs sur la piste y centre la poignée puis la fait glisser.
  Couleurs : `track_color` (piste) et `thumb_color` (poignée) ;
- `horizontal_scroll: true` (faux par défaut) : la largeur du contenu est
  celle que mesurent les enfants (`MeasureContentWidth()`, padding compris,
  `GetContentWidth()`). Si elle dépasse, les enfants prennent cette largeur
  et une barre horizontale apparaît en bas (même règles que la verticale).
  `HorizontalWheel` fait défiler (hook `OnHorizontalScroll`), et la molette
  verticale aussi quand le contenu tient en hauteur. Par code :
  `ScrollHorizontallyTo`, `ScrollHorizontallyBy`, `GetHorizontalScroll()`.
  `GetViewSize()` donne la partie visible, sans les barres.

`MeasureContentWidth()` est la largeur dont un élément a besoin : par défaut
sa largeur (`size`) ou, si c'est plus, le plus large de ses enfants visibles
(position comprise) ; un texte mesure sa chaîne, un nœud d'arbre son libellé
et ses enfants décalés du retrait.

```yaml
list:
  type: UIScrollView
  size: [0, 92]
  spacing: 4
  children:
    item_1: {type: assets/ui/text_button.ui.yaml, size: [0, 28]}
```

#### Liste virtualisée

`UIVirtualList` (`src/ui/UIVirtualList.h`) est une vue défilante pour de
longues listes de textes, au-delà de `MaxChildren` : elle garde jusqu'à
`MaxItems` (512) textes mais seulement les boutons des lignes visibles (au
plus `MaxRows`, 64), réaffectés au défilement. Deux espaceurs, au-dessus et
au-dessous, prennent la place des lignes non affichées, donc la barre de
défilement reste juste.

- `AddItem(texte)`, `RemoveItem(texte)`, `ClearItems()` : la liste garde des
  `std::string_view`, le texte doit vivre ailleurs (`RemoveItem` compare
  l'adresse) ;
- `Filter(filtre)` : n'affiche que les textes qui le contiennent (sans
  casse) ; `GetMatchingCount()` ;
- les lignes sont créées par le propriétaire : tant que `NeedsRow()`, il
  ajoute un `UIButton` sous `GetNextRowParent()`, avec un `UIText` nommé
  `label` (`RowLabelName`), puis appelle `AddRow(bouton)` ;
- `FindItem(bouton)` donne l'index du texte affiché par un bouton
  (`NoItem` si aucun) ; `row_height` par code (`SetRowHeight`, 28 par
  défaut).

Utilisée par `EditorAssetList` (listes de l'éditeur) et `UISuggestionList`
(suggestions de l'inspecteur). Au clavier, la navigation ne fait pas défiler
au-delà des lignes affichées : la molette et la barre, oui.

## Éléments

### Panneau

`UIPanel` (`src/ui/UIPanel.h`) remplit son rectangle :

- `background_color` : couleur de fond (blanc par défaut) ;
- `outline_color`, `outline_thickness` : contour dessiné à l'intérieur du
  rectangle (épaisseur 0 par défaut, jamais négative) ;
- `texture` : texture optionnelle (`AssetHandle<TextureAsset>`), étirée sur
  tout le rectangle et teintée par la couleur de fond ; liable à une data
  source de type `AssetHandle<TextureAsset>` (voir
  [Liaison des champs](#liaison-des-champs)) ;
- `area` : zone de la texture utilisée (toute la texture par défaut), liable ;
- `slice_top_left`, `slice_bottom_right` : marges du nine slice, en pixels de
  la texture (voir plus bas) ;
- `texel_size` : taille à l'écran d'un pixel de la texture pour les coins et
  bords du nine slice (1 par défaut, toujours positive).

#### Nine slice

Avec des marges, la texture (ou `area`) est coupée en 9 : les 4 coins gardent
leur taille, les bords haut et bas s'étirent en largeur, les bords gauche et
droit en hauteur, le centre dans les deux sens. `texel_size: 3` dessine chaque
pixel de la texture sur 3 × 3 pixels, comme les sprites du jeu. Un panneau
doit mesurer au moins `(slice_top_left + slice_bottom_right) × texel_size`.
Avec une texture découpée, le contour (`outline_*`) n'est pas dessiné.

```yaml
type: UIPanel
texture: assets/textures/ui_sheet.png
slice_top_left: [2, 2]
slice_bottom_right: [2, 2]
texel_size: 3
```

Pour l'art : coins libres, bords identiques sur toute leur longueur et centre
uni (ils sont étirés, pas répétés) ; laisser 1 px transparent entre deux
cadres d'une même planche.

### Texte

`UIText` (`src/ui/UIText.h`) dessine une ligne de texte dans son rectangle :

- `string` : le texte, en UTF-8 ; liable à une data source (voir
  [Liaison des champs](#liaison-des-champs)) ;
- `font` : la police (`AssetHandle<FontAsset>`), par exemple
  `assets/fonts/alagard.ttf` ; sans police ou sans texte, rien n'est dessiné ;
- `character_size` : taille en pixels virtuels (16 par défaut, toujours
  positive) ;
- `color` : couleur du texte (blanc par défaut) ;
- `alignment` : place du texte dans le rectangle, de `(0, 0)` (haut gauche) à
  `(1, 1)` (bas droite) ; `(0.5, 0.5)` le centre. La position est arrondie au
  pixel pour garder les polices bitmap nettes ;
- `wrap` : passe à la ligne entre les mots pour tenir dans la largeur du
  rectangle (`false` par défaut) ; avec `fit_content`, la hauteur suit le
  nombre de lignes ;
- `scroll` : un `*.text_scroll.yaml` qui fait défiler un texte plus grand que
  son rectangle (voir plus bas).

Le texte est coupé au bord de son rectangle.

Un texte du jeu (police Alagard) ne doit contenir ni accent ni caractère peu
commun : la police n'a que l'ASCII imprimable (voir
[skills.md](skills.md#texte-affiché-au-joueur--ascii-uniquement)). Les
textes de l'éditeur (Roboto) peuvent en contenir.

#### Défilement (`*.text_scroll.yaml`)

`TextScroll` (`src/assets/TextScroll.h`) est un data asset : le texte reste
immobile `start_pause`, défile à `speed` pixels par seconde dans `direction`
jusqu'à montrer sa fin, reste immobile `end_pause`, puis recommence. Un texte
qui tient dans son rectangle ne bouge pas.

```yaml
# assets/ui/horizontal.text_scroll.yaml
direction: [1, 0]
speed: 30
start_pause: 1
end_pause: 1
```

Exemples : `assets/ui/horizontal.text_scroll.yaml` (nom sur les cartes de
skill), `assets/ui/vertical.text_scroll.yaml`.

### Bouton

`UIButton` (`src/ui/UIButton.h`) est un panneau focusable par défaut :

- `normal_color`, `focused_color` : couleur de fond sans et avec le focus
  (gris foncé et gris clair par défaut). Elles remplacent `background_color`
  du panneau ; contour et texture restent ceux du panneau ;
- le libellé n'est pas géré par le bouton : on lui ajoute un enfant (texte,
  image…) ;
- `Press()` notifie les abonnés, puis exécute les commandes du champ
  `on_press` (voir [Commandes](#commandes)) ; la validation (`Submit` au
  clavier ou clic de la souris) appelle `Press()`.

```yaml
plus:
  type: UIButton
  on_press: {command: add, params: [{source: demo.progress}, 0.1]}
```

Un abonné est un `ZObject` qui implémente `IUIButtonListener`
(`OnButtonPressed(UIButton &)`), abonné avec `Subscribe(HandleOf(*this))` et
désabonné avec `Unsubscribe` (4 abonnés au plus). Un abonné détruit est
ignoré. Exemple dans un écran :

```cpp
class PauseScreen : public UIScreen, public IUIButtonListener {
  void OnInitialize(const GameContext &) override {
    m_resume = AddChild<UIButton>();
    m_resume.Get().Subscribe(HandleOf(*this));
  }
  void OnButtonPressed(UIButton &button) override { ... }
  Handle<UIButton> m_resume;
};
```

### Champ de texte

`UITextField` (`src/ui/UITextField.h`) est un panneau focusable qui affiche
et édite une chaîne (`string`, UTF-8) :

- la validation (`Submit` ou clic) commence l'édition : le champ capture
  alors le clavier (voir [Focus et navigation](#focus-et-navigation)) et lit
  la saisie de texte de l'`InputManager` (voir
  [input.md](input.md#saisie-de-texte-textinput)) ; un caret marque la
  position, déplacée par les flèches gauche et droite, Début et Fin ;
  Retour arrière et Suppr effacent ;
- Entrée valide : la chaîne éditée remplace `string`, puis les commandes du
  champ `on_submit` sont exécutées. Perdre le focus (clic sur un autre
  élément) valide aussi ; Échap (`Cancel`) annule et garde l'ancienne chaîne.
  Par code : `StartEditing()`, `Submit()`, `CancelEditing()`, `IsEditing()` ;
  `GetString()` donne la chaîne validée, `GetTypedString()` le texte affiché
  (en cours de saisie pendant l'édition) ;
- `font`, `character_size` (16 par défaut), `text_color` (blanc) et
  `padding` (marge à gauche, 4 par défaut) règlent le texte, centré
  verticalement ;
- `normal_color`, `focused_color` et `editing_color` : couleur de fond sans
  focus, avec focus et pendant l'édition. Elles remplacent `background_color`
  du panneau ;
- le texte est découpé au bord du champ (moins `padding` de chaque côté).
  Pendant l'édition, il défile horizontalement juste assez pour garder le
  curseur visible, sans laisser de vide à droite (`GetTextOffset()`) ; hors
  édition, il est montré depuis le début.

```yaml
name:
  type: UITextField
  size: [0, 40]
  string: "Joueur"
  font: assets/fonts/alagard.ttf
```

### Arbre

`UITreeView` (`src/ui/UITreeView.h`) est une vue défilante qui affiche un
arbre de nœuds (`UITreeNode`), rempli par code :

```cpp
UITreeView &tree = screen.FindChild<UITreeView>("elements").Get();
const Handle<UITreeNode> window = tree.AddNode("window");
window.Get().AddNode("title");
```

- Chaque nœud est une ligne de `row_height` (24 par défaut) : un bouton de
  pliage (`-` déplié, `+` plié, vide et non focusable pour une feuille) puis
  le libellé, un bouton. Ses nœuds enfants suivent, décalés de `indent` (16
  par défaut) ; un nœud plié (`SetExpanded(false)`) cache ses enfants. Les
  nœuds sont dépliés par défaut.
- La structure suit celle des éléments : au plus `UIElement::MaxChildren`
  nœuds à la racine de l'arbre, et (moins les deux boutons) par nœud.
- Cliquer (ou valider) un libellé sélectionne le nœud (`Select`,
  `GetSelected()`), surligné en `selected_color`, puis exécute les commandes
  de `on_select`. `Clear()` retire tous les nœuds et la sélection.
- `font` est obligatoire avant d'ajouter un nœud (Fatal sinon) ;
  `character_size` (16 par défaut) règle les libellés.

### Inspecteur

`UIInspector` (`src/ui/UIInspector.h`) est une vue défilante qui édite les
champs d'un mapping d'un `YamlDocument` (édition au niveau du YAML, pour les
éditeurs) :

```cpp
FieldNameCollector fields(context.Assets);
element.Describe(fields);
inspector.Inspect(document, document.GetRoot().Find("children").Find("bar"),
                  fields);
```

- `FieldNameCollector` (`src/core/FieldNameCollector.h`) est un
  `FieldVisitor` qui relève les noms des champs passés par un `Describe`
  (dans l'ordre, sans doublon, au plus 64), sans rien modifier. Un objet
  polymorphe est un seul champ. `IsBindable(index)` dit si le champ est une
  valeur liable (voir [Liaison des champs](#liaison-des-champs)).
- Chaque champ est une ligne : son nom (sur `label_width`, 140 par défaut),
  puis un `UITextField` qui contient le texte YAML de sa valeur sur une
  ligne (`FormatInline`), vide si le mapping n'a pas la clé (valeur par
  défaut ou héritée). Au plus `MaxRows` (32) champs.
- Valider un champ réécrit la valeur dans le document
  (`SetValueFromText`) et affiche sa forme normalisée ; un texte vide retire
  la clé ; un texte qui n'est pas du YAML valide est refusé et l'ancienne
  valeur revient. Le document n'est pas sauvegardé : après un changement,
  `ConsumeChange()` est vrai une fois et les commandes de `on_change` sont
  exécutées. La valeur n'est pas vérifiée contre le type du champ, c'est le
  rechargement de l'asset qui le fera.
- Un champ liable a en plus, à droite, un bouton (`ModeButtonWidth`, 40) qui
  bascule entre `val` (texte YAML de la valeur, comme ci-dessus) et `src` :
  le champ ne contient que le nom de la source, et le valider écrit
  `{source: nom}` (un nom invalide est refusé). Si la valeur est déjà une
  liaison, seul son `source` change : `filter` et `params` restent. Basculer
  ne modifie pas le document, seulement ce que montre le champ. Une ligne
  s'ouvre en `src` si sa valeur a un `source`. Par code : `IsSourceMode(ligne)`,
  `SetSourceMode(ligne, mode)`.
- `Inspect` réutilise les lignes existantes (les lignes en trop sont
  cachées), on peut donc changer de mapping à chaque frame. `Clear()` cache
  tout. `font` est obligatoire ; `character_size` (16), `row_height` (28).

### Séparateur

`UISplitter` (`src/ui/UISplitter.h`) est un panneau qu'on fait glisser à la
souris (capture du pointeur, voir [Focus et navigation](#focus-et-navigation))
le long d'un axe, pour redimensionner des panneaux voisins :

- `axis` : `x` (glisse horizontalement, par défaut) ou `y` ;
- `min_offset`, `max_offset` (0 par défaut) : bornes du décalage ;
- glisser déplace le séparateur de son `position` d'origine du décalage
  (`GetOffset()`, `SetOffset()` le borne). Il ne touche pas à ses voisins :
  c'est à son propriétaire de les redimensionner en lisant le décalage
  (l'éditeur le fait à chaque `Update`).

```yaml
splitter:
  type: UISplitter
  axis: x
  min_offset: -120
  max_offset: 400
  anchor_max: [0, 1]
  position: [284, 0]
  size: [8, 0]
```

### Barre de progression

`UIProgressBar` (`src/ui/UIProgressBar.h`) dessine un fond puis un
remplissage sur son rectangle.

| Champ              | C++                  | Défaut          |
|--------------------|----------------------|-----------------|
| `progress`         | `SetProgress`        | `0`             |
| `background_color` | `SetBackgroundColor` | noir            |
| `fill_color`       | `SetFillColor`       | blanc           |
| `fill_direction`   | `SetFillDirection`   | `left_to_right` |

- `progress` va de 0 (vide) à 1 (pleine) ; une valeur hors de cet
  intervalle est une erreur fatale. Liable à une data source (voir
  [Liaison des champs](#liaison-des-champs)).
- `fill_direction` : `left_to_right`, `right_to_left`, `bottom_to_top` ou
  `top_to_bottom` (`UIFillDirection`).

La progression peut aussi venir d'une data source (voir
[Liaison](data-sources.md#liaison-datasourcebindingt)) :

```cpp
bar.BindProgress(context.DataSources.Acquire(PlayerHealthRatio));
```

- `BindProgress(accès)` ou `BindProgress(source)` (source possédée par
  l'appelant, par exemple une `ConstantDataSource`) ; `UnbindProgress()`
  délie, et le `CleanUp` de la barre délie toujours.
- La valeur est appliquée dans l'`Update` de la barre, au premier `Update`
  après le `Bind` puis à chaque changement de la source. Une barre dont
  l'update est suspendu (écran sous un modal) rattrape la valeur à la reprise.
- Une valeur de source hors de [0, 1] est ramenée dans l'intervalle (pas
  d'erreur fatale, la source ne dépend pas de la barre).
- `SetProgress` reste utilisable, mais un changement de la source liée
  l'écrase ensuite.

### Liaison des champs

`string` (texte), `progress` (barre) et `texture` (panneau, donc bouton)
sont des valeurs liables
(`BindableValue`, voir
[data-sources.md](data-sources.md#valeur-liable-bindablevaluet)) : en YAML,
une valeur brute, une data source déclarée par nom, ou une source passée par
un filtre (voir [format-yaml.md](format-yaml.md#valeurs-liables)).

```yaml
health: {type: UIText, string: {source: player.health, filter: rounded}}
health_bar: {type: UIProgressBar, progress: {source: player.health_ratio}}
```

- Une valeur brute est appliquée tout de suite, à la lecture.
- Une source est liée à l'`Initialize` de l'élément, appliquée à chaque
  `Update` où elle a changé, et déliée à son `CleanUp`, comme
  `BindProgress` / `BindString` en C++.
- Le nom d'une source est cherché d'abord dans les sources locales de
  l'élément puis de ses ancêtres (clé `sources` d'un UI asset), ensuite parmi
  les sources déclarées globalement (voir
  [data-sources.md](data-sources.md#sources-locales-de-lui)). `UIElement`
  implémente pour cela `IDataSourceScope`.
- Pour lister ces sources (dans un éditeur, par exemple), `UISourceList`
  (`src/ui/UISourceList.h`, au plus 256) les relève sur un élément déjà
  initialisé, avec leur nom, leur type (`GetTypeName`, nom du type de
  valeur, `?` s'il n'en a pas) et `IsGlobal` :
  - `CollectDeclared(élément)` : les sources locales de l'élément, celles
    que son UI asset déclare (`sources:`), donc celles qu'on peut lui passer
    (`pass:`) ;
  - `CollectAccessible(élément)` : celles que cet élément peut utiliser, dans
    l'ordre de recherche ci-dessus (lui, ses ancêtres, puis les globales) ;
    un nom masqué par une source plus proche n'apparaît qu'une fois. Les
    sources qu'un parent peut passer à une instance sont celles accessibles
    depuis ce parent.
- Le texte se lie aussi par code : `BindString(accès)` ou
  `BindString(source)`, `UnbindString()`, `IsStringBound()`. `SetString` reste
  utilisable, mais un changement de la source liée l'écrase ensuite.
- La texture aussi : `BindTexture(accès)` ou `BindTexture(source)`,
  `UnbindTexture()`, `IsTextureBound()` ; `SetTexture` reste utilisable de la
  même façon.

### Commandes

Une commande est une fonction C++ statique, qui ne renvoie rien, enregistrée
par nom (`UICommand`, `src/ui/UICommand.h`), comme les filtres de data
sources. C'est le seul code C++ qu'un écran décrit en YAML appelle.

```cpp
namespace {
UI_COMMAND("add", Add, zorynth::ValueDataSource<float> &target,
           const float &amount) {
  target.Set(target.GetValue() + amount);
}
} // namespace
```

- `UI_COMMAND(nom, fonction, paramètres...)` déclare la fonction,
  l'enregistre sous `nom` (`UICommandRegistration`) puis ouvre sa
  définition : on ne peut pas oublier l'enregistrement.

- Le genre de chaque paramètre vient de son type C++ : `const T &` est lu
  (une data source de type `T`), `ValueDataSource<T> &` est écrit (une source
  simple de type `T`), `UIElement &` est un élément d'UI.
- Au plus `UICommand::MaxParams` (4) paramètres, `MaxCommands` (64)
  commandes ; un nom enregistré deux fois : `Fatal`.
- `Execute(arguments, count)` appelle la fonction ; chaque `UICommandArgument`
  donne la source ou l'élément du paramètre. Nombre d'arguments, source
  absente ou d'un autre type, source écrite qui n'est pas une source simple,
  élément absent : `Fatal`.
- `Find(nom)`, `GetParamCount()` et `GetParam(index)` (genre et type de
  valeur) servent à vérifier un appel avant de l'exécuter.

Un champ `UICommandList` (`src/ui/UICommandList.h`) décrit en YAML un appel
de commande, ou une liste d'appels exécutés dans l'ordre :

```yaml
on_press: {command: add, params: [{source: demo.progress}, 0.1]}
on_press:
  - {command: add, params: [{source: demo.progress}, 0.1]}
  - {command: add, params: [{source: player.health}, {source: demo.progress}]}
```

- Un paramètre lu est une valeur brute (si son type a un nom, voir
  [data-sources.md](data-sources.md#types-de-valeur-par-nom)) ou
  `{source: nom}` ; un paramètre écrit est forcément `{source: nom}`, d'une
  source simple ; un paramètre élément est `self` (l'élément qui porte le
  champ) ou l'id d'un élément du même UI asset.
- Un paramètre `const UIPassedSources &` reçoit des sources à passer à un
  autre élément : un mapping `{nom chez lui: nom d'une source}`, la source
  étant cherchée comme une liaison (`{}` pour n'en passer aucune). Au plus
  `UIPassedSources::MaxSources` (8) par liste ; `PassTo(élément)` les passe
  avec `PassSource` (voir
  [data-sources.md](data-sources.md#sources-passées-par-le-créateur)).
- Les sources sont cherchées comme pour une liaison : sources locales de
  l'élément et de ses ancêtres, puis sources déclarées.
- Au plus `UICommandList::MaxCalls` (8) appels.
- Tout est vérifié à la lecture, donc dès `--validate` : commande inconnue,
  mauvais nombre de paramètres, valeur invalide, source inconnue, d'un autre
  type ou non inscriptible, élément inconnu, clé inconnue.
- En C++ : `Bind(registre, élément)` résout les sources et les éléments (les
  ids sont cherchés depuis `FindAssetRoot()` de l'élément), à faire dans
  l'`OnInitialize` de l'élément ; `Execute()` exécute les appels dans
  l'ordre ; `Unbind()` lâche les accès, dans l'`OnCleanUp`.

Commandes du jeu, rangées par scope dans `src/commands/<Scope>Commands.cpp`
(`ValueCommands.cpp` : `add`, `add_clamped` ; `ScreenCommands.cpp` :
`open_screen`, `close_screen` ; `SceneCommands.cpp` : `load_scene`,
`quit_game`) :

| Nom            | Paramètres                                     | Effet                                          |
| -------------- | ---------------------------------------------- | ---------------------------------------------- |
| `add`          | `float` écrit, `float` lu                      | ajoute le second au premier                    |
| `add_clamped`  | `float` écrit, `float` lu, minimum, maximum    | ajoute, puis borne entre le minimum et le maximum |
| `open_screen`  | élément, `ui` lu, sources passées              | empile l'écran et lui passe les sources        |
| `close_screen` | élément                                        | ferme l'écran qui contient l'élément           |
| `load_scene`   | élément, scène                                 | charge la scène à la fin de la frame           |
| `quit_game`    | élément                                        | ferme le jeu à la fin de la frame              |

```yaml
open_options:
  type: UIButton
  on_press:
    command: open_screen
    params: [self, assets/screens/options.ui.yaml, {target.volume: menu.volume}]
close:
  type: UIButton
  on_press: {command: close_screen, params: [self]}
```

- `open_screen` retrouve le `UIRoot` de l'élément (`UIRoot::FindOwner`) et
  empile l'écran avec `UIRoot::OpenScreen(layout)`, qui demande un `UIRoot`
  initialisé (il garde l'`AssetManager` du contexte). Les sources sont
  passées avant l'initialisation de l'écran, au prochain `Update`. Un nom
  passé que l'écran ouvert ne déclare pas n'est détecté qu'à l'ouverture
  (`Fatal`), pas à la validation.
- `close_screen` ferme le plus proche `UIScreen` parmi l'élément et ses
  ancêtres (`Close()`, retiré au prochain `Update` du `UIRoot`).

## UIRoot

`UIRoot` (`src/ui/UIRoot.h`) possède son propre `ZObjectRegistry` et
l'élément racine (`GetRoot()`). On construit l'UI en ajoutant des enfants à
cette racine.

### Résolution virtuelle

Les coordonnées de l'UI sont des pixels virtuels. La zone de l'UI couvre
toute la cible de rendu (la fenêtre) : de `(0, 0)` à la taille de la cible
divisée par l'échelle (`ComputeVirtualSize`). Les ancres collent donc aux
vrais bords de la fenêtre.

- Facteur d'échelle entier (`ComputeScale`) : le plus grand entier tel que la
  taille de référence (`UIRoot::DefaultReferenceSize`, 800×800, modifiable
  avec `SetReferenceSize`) multipliée tienne dans la cible, au minimum 1. La
  référence garantit donc une zone d'au moins 800×800 pixels virtuels quand la
  fenêtre est assez grande, et ne sert qu'à ça.
- Au rendu, l'UI est dessinée avec sa propre `sf::View` (`CreateView`), qui
  couvre toute la cible ; la vue précédente est restaurée après le dessin.
- `MapPixelToUI(pixel)` convertit un pixel de la cible en coordonnées UI
  (division par l'échelle), d'après la taille de la cible du dernier `Render`
  (pour la souris). L'UI ne connaît pas la fenêtre.

### Mise en page

À chaque `Update`, après l'update de l'arbre, la racine est mise en page sur
toute la zone de l'UI (taille de la cible du dernier `Render`, 800×800 avant
le premier) : les éléments ajoutés pendant la frame sont placés avant le
rendu.

### Pile d'écrans

`UIScreen` (`src/ui/UIScreen.h`) est un élément plein cadre (ancres 0 → 1)
avec un drapeau modal (`SetModal`, champ `modal`).

- `PushScreen<T>()` ajoute l'écran comme enfant de la racine, donc dessiné
  au-dessus des précédents, et renvoie son `Handle<T>`. Au plus
  `UIRoot::MaxScreens` écrans.
- `PushScreen<T>(layout, assets)` empile un `T` (`UIScreen` par défaut) puis
  lui applique un UI asset (voir [assets.md](assets.md#ui-assets-uiyaml)) :
  ses champs et ses enfants existent dès le retour, avant son `Initialize`.
  Un écran à comportement retrouve ses éléments dans son `OnInitialize` :

  ```cpp
  m_ui.PushScreen<PauseScreen>(*layout, context.Assets);

  void PauseScreen::OnInitialize(const GameContext &) {
    m_resume = FindChild<UIButton>("resume");
    if (m_resume.IsValid()) {
      m_resume.Get().Subscribe(HandleOf(*this));
    }
  }
  ```
- `PopScreen()` retire l'écran du sommet : il est caché et suspendu tout de
  suite, puis détruit au prochain `Update`. `Fatal` si la pile est vide.
- `Close()` sur un écran, à n'importe quelle place de la pile : il est retiré
  au début du prochain `Update` de `UIRoot`, comme avec `PopScreen()`
  (`IsCloseRequested()` dit si c'est demandé). Un écran peut ainsi se fermer
  lui-même, par exemple dans `OnCancel`.
- `GetTopScreen()` (handle invalide si vide) et `GetScreenCount()`.
- Tous les écrans de la pile sont dessinés, mais seuls ceux à partir du
  dernier écran modal (inclus) jusqu'au sommet sont mis à jour : `UIRoot`
  règle `SetUpdateEnabled` des écrans au début de chaque `Update`.

### HUD

Le HUD est décrit par l'UI asset `assets/screens/hud.ui.yaml`, sans classe
C++ : la scène principale le déclare dans son champ `ui`, et `Scene`
l'empile au démarrage comme premier écran de la pile (un simple `UIScreen`),
les autres écrans viennent par-dessus. Il est non modal et n'a aucun élément focusable : il ne bloque
donc ni les actions de jeu ni l'update des écrans qu'il porte.

Tout est en haut à gauche, dans des cadres en nine slice tirés de
`ui_sheet.png` (coins de 2 px, `texel_size: 3`) :

- `portrait_frame` : le portrait du chevalier (`icon_sheet.png`), remplacé par
  sa version blessée quand `player.low_health` est vrai (sous 30 % de vie) ;
- `health_frame` : la barre de vie rouge, liée à `player.health_ratio` ;
- `experience_frame` : la barre d'expérience bleue, liée à
  `player.experience_ratio` ;
- `level_frame` : le niveau du joueur (`player.level`, filtre `rounded`).

Les sources sont décrites dans
[Sources du jeu](data-sources.md#sources-du-jeu).

### Écran de démo

L'écran de démo (`assets/screens/ui_demo.ui.yaml`) montre les éléments de
base : écran modal, panneau centré, conteneurs, texte en Alagard, barre de
progression, boutons (`-` et `+` changent la barre par dixièmes entre 0 et
100 %, `Fermer` ou `Échap` ferment l'écran) un champ de texte et une liste défilante (`UIScrollView`). En debug, `F3` (`ToggleUIDemo`)
l'ouvre ou le ferme ; ouvert, il prend `WASD` et les flèches au déplacement.

Il est entièrement décrit en YAML, sans classe C++ : c'est un `UIScreen`
empilé avec `PushScreen(layout, assets)`.

- La progression est une data source locale de l'écran (`demo.progress`, un
  `float`).
- La barre est l'élément YAML `assets/ui/labeled_bar.ui.yaml` : un
  `UIProgressBar` avec son pourcentage (`bar.value`, et `bar.label` filtrée
  par `percent`). La démo lui passe `demo.progress` (`pass`) et surcharge
  sa taille et sa couleur.
- Les boutons sont l'élément YAML `assets/ui/text_button.ui.yaml` (un
  `UIButton` avec un texte `label`) : chaque instance surcharge le texte de
  `label` et son `on_press`. `-` et `+` appellent `add_clamped` sur
  `demo.progress` ; `Fermer` appelle `close_screen`, comme le `on_cancel` de
  l'écran (voir [Commandes](#commandes) et
  [Éléments en YAML](assets.md#éléments-en-yaml)).

### Focus et navigation

Un élément est focusable avec `SetFocusable(true)` (champ `focusable`, faux
par défaut). Il lit `IsFocused()` pour son rendu et surcharge les hooks
`OnFocusGained`, `OnFocusLost` et `OnSubmit` (validation). Un écran exécute
les commandes de son champ `on_cancel`, puis appelle `OnCancel` (rien par
défaut), qu'une classe d'écran peut surcharger. Une classe d'écran qui
surcharge `OnInitialize` ou `OnCleanUp` appelle celle de `UIScreen`, qui lie
`on_cancel`.

`UIRoot` garde un seul élément focusé (`GetFocus()`), choisi parmi les
focusables visibles de l'écran du sommet (un élément caché cache aussi ses
enfants). À chaque `Update`, après la mise en page :

- si l'élément focusé n'est plus un de ces candidats (retiré, caché, devenu
  non focusable, ou l'écran du sommet a changé), il perd le focus et le
  premier candidat dans l'ordre de l'arbre le prend ; pas de candidat, pas de
  focus. Un élément nettoyé (`CleanUp`) perd toujours son focus ;
- la map `action::UI` est activée s'il y a au moins un candidat, désactivée
  sinon : un écran sans focusable (HUD) ne bloque pas les actions de jeu ;
- si l'élément focusé capture le clavier (`IsCapturingKeyboard()`, vrai pour
  un champ de texte en cours d'édition) au début ou à la fin de l'`Update`
  des éléments, `Navigate`, `Submit` et `Cancel` sont ignorées (l'élément
  les lit lui-même) et le survol de la souris ne déplace pas le focus ; le
  clic reste actif ;
- sinon, les actions UI sont appliquées :
  - `Navigate`, quand sa direction change et n'est pas nulle (pas de
    répétition tant qu'elle est maintenue) : focus sur le candidat dont le
    centre est dans le demi-plan de la direction, avec le plus petit score
    distance + 2 × écart latéral ; aucun, le focus ne bouge pas ;
  - `Submit` : `OnSubmit` de l'élément focusé ;
  - `Cancel` : `on_cancel` puis `OnCancel` de l'écran du sommet ;
  - souris (`Pointer`, converti avec `MapPixelToUI`) : quand elle bouge, le
    candidat survolé prend le focus ; `Click` donne le focus au candidat sous
    la souris et appelle son `OnSubmit`. En cas de chevauchement, le dernier
    dessiné (le plus profond) gagne. Un candidat découpé par un ancêtre
    (`clip_children`) n'est touché que dans la partie visible ;
  - molette (`Wheel`) : `OnScroll` du plus profond élément sous la souris
    qui la prend (voir [Vue défilante](#vue-défilante)), et de même
    `HorizontalWheel` avec `OnHorizontalScroll` ;
  - glisser : au clic, avant tout, le plus profond élément sous la souris
    qui le prend (`OnPointerPressed(point)` vrai) capture le pointeur ; tant
    que `Click` reste enfoncé, il reçoit `OnPointerDragged(point)` à chaque
    frame, puis `OnPointerReleased()`. Pendant la capture, ni survol ni clic
    ni molette. Aucun ne le prend : clic normal ci-dessus.

Les mêmes effets sont appelables par code : `Navigate(direction)`,
`Submit()`, `Cancel()`, `PointAt(point)`, `ClickAt(point)`,
`ScrollAt(point, delta)`, `ScrollHorizontallyAt(point, delta)`,
`PressAt(point)`, `DragTo(point)` et
`ReleasePointer()` (points en coordonnées UI).

### Ordre dans la boucle

Chaque `Scene` possède un `UIRoot` (`Scene::GetUI()`) :

- `Initialize` après le `World`, puis empile l'UI asset du champ `ui` de la
  scène s'il y en a un ; `CleanUp` avant le `World` ;
- `Update(context)` avant `World::Update` (donc après
  `InputManager::Update`, appelé par `Game`) ;
- `Render` après `World::Render`, donc par-dessus le monde.
