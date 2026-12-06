# UI

L'UI est un arbre d'éléments séparé du `World` (`src/ui/`). Elle n'utilise ni
entités ni components.

## UIElement

`UIElement` (`src/ui/UIElement.h`) est un `ZObject` et un `sf::Drawable`.

- Arbre : chaque élément a un parent et jusqu'à `UIElement::MaxChildren`
  enfants. `AddChild<T>()` crée l'enfant dans le registre du parent et
  renvoie un `Handle<T>` ; le parent possède ses enfants.
- Retrait : `RemoveChild(child)` ou `Destroy()` sont différés au début du
  prochain `Update` du parent, qui nettoie puis détruit l'enfant.
- Cycle de vie : `Initialize`, `Update` et `CleanUp` sont récursifs. Un enfant
  ajouté en cours de route est initialisé au prochain `Update` de son parent.
  Pour du comportement propre, surcharger `OnInitialize`, `OnUpdate` et
  `OnCleanUp`. `SetUpdateEnabled(false)` suspend l'`Update` de l'élément et de
  ses descendants (retraits différés compris) ; ils restent dessinés.
- Dessin : surcharger `DrawSelf`. L'élément se dessine puis dessine ses
  enfants dans l'ordre ; un élément invisible (`SetVisible(false)`) ne dessine
  ni lui ni ses enfants.
- Auto-enregistrement : chaque type d'élément s'enregistre depuis son propre
  `.cpp`, en une ligne, pour être créé par nom plus tard :

```cpp
namespace {
const zorynth::UIElementRegistration<zorynth::MyElement>
    Registration("MyElement");
} // namespace
```

`Describe(FieldVisitor &)` décrit les champs de l'élément, comme pour les
components (voir [format-yaml.md](format-yaml.md)).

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

## Éléments

### Panneau

`UIPanel` (`src/ui/UIPanel.h`) remplit son rectangle :

- `background_color` : couleur de fond (blanc par défaut) ;
- `outline_color`, `outline_thickness` : contour dessiné à l'intérieur du
  rectangle (épaisseur 0 par défaut, jamais négative) ;
- `texture` : texture optionnelle (`AssetHandle<TextureAsset>`), étirée sur
  tout le rectangle et teintée par la couleur de fond.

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
  intervalle est une erreur fatale.
- `fill_direction` : `left_to_right`, `right_to_left`, `bottom_to_top` ou
  `top_to_bottom` (`UIFillDirection`).

## UIRoot

`UIRoot` (`src/ui/UIRoot.h`) possède son propre `ZObjectRegistry` et
l'élément racine (`GetRoot()`). On construit l'UI en ajoutant des enfants à
cette racine.

### Résolution virtuelle

Les coordonnées de l'UI sont des pixels virtuels, de `(0, 0)` à la taille de
référence (`UIRoot::DefaultReferenceSize`, 800×800, modifiable avec
`SetReferenceSize`).

Au rendu, l'UI est dessinée avec sa propre `sf::View` (`CreateView`) :

- facteur d'échelle entier (`ComputeScale`) : le plus grand entier tel que la
  référence multipliée tienne dans la fenêtre, au minimum 1 ;
- zone centrée dans la fenêtre ; si la fenêtre est plus petite que la
  référence, l'UI déborde de façon égale des deux côtés ;
- la vue précédente de la fenêtre est restaurée après le dessin.

`MapWindowToUI(pixel, target)` convertit un pixel de la fenêtre en
coordonnées UI avec la même vue (pour la souris).

### Mise en page

À chaque `Update`, après l'update de l'arbre, la racine est mise en page sur
`(0, 0)` → taille de référence : les éléments ajoutés pendant la frame sont
placés avant le rendu.

### Pile d'écrans

`UIScreen` (`src/ui/UIScreen.h`) est un élément plein cadre (ancres 0 → 1)
avec un drapeau modal (`SetModal`, champ `modal`).

- `PushScreen<T>()` ajoute l'écran comme enfant de la racine, donc dessiné
  au-dessus des précédents, et renvoie son `Handle<T>`. Au plus
  `UIRoot::MaxScreens` écrans.
- `PopScreen()` retire l'écran du sommet : il est caché et suspendu tout de
  suite, puis détruit au prochain `Update`. `Fatal` si la pile est vide.
- `GetTopScreen()` (handle invalide si vide) et `GetScreenCount()`.
- Tous les écrans de la pile sont dessinés, mais seuls ceux à partir du
  dernier écran modal (inclus) jusqu'au sommet sont mis à jour : `UIRoot`
  règle `SetUpdateEnabled` des écrans au début de chaque `Update`.

### Ordre dans la boucle

`Game` possède un `UIRoot` :

- `Initialize` après la scène, `CleanUp` avant la scène ;
- `Update` après `InputManager::Update` et avant `Scene::Update` ;
- `Render` après `Scene::Render`, donc par-dessus le monde.
