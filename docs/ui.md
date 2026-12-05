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
  `OnCleanUp`.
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

### Ordre dans la boucle

`Game` possède un `UIRoot` :

- `Initialize` après la scène, `CleanUp` avant la scène ;
- `Update` après `InputManager::Update` et avant `Scene::Update` ;
- `Render` après `Scene::Render`, donc par-dessus le monde.
