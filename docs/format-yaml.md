# Format YAML des champs

## Principe

Un objet décrit ses champs une seule fois, dans `Describe(FieldVisitor &)` :

```cpp
void zorynth::Transform::Describe(FieldVisitor &visitor) {
  sf::Vector2f position = GetLocalPosition();
  sf::Angle rotation = GetLocalRotation();
  sf::Vector2f scale = GetLocalScale();
  visitor.Field("position", position);
  visitor.Field("rotation", rotation);
  visitor.Field("scale", scale);
  SetLocal(position, rotation, scale);
}
```

`FieldVisitor` (`src/core/FieldVisitor.h`) est l'interface ;
`YamlFieldReader` (`src/yaml/YamlFieldReader.cpp`) l'implémente pour lire un
mapping YAML. Le même `Describe` sert aux components, aux data assets et aux
types polymorphes.

Règles de lecture :

- un champ absent du YAML laisse la valeur actuelle intacte (valeur par
  défaut, ou valeur héritée d'un `parent:`) ;
- un champ présent dans le YAML mais jamais demandé par `Describe` est une
  erreur (`unknown field`) ;
- les clés en double sont refusées, un seul document YAML par fichier ;
- au plus `YamlFieldReader::MaxFields` (64) champs par mapping.

## Types supportés

| Type C++                     | YAML                         | Remarque                              |
| ---------------------------- | ---------------------------- | ------------------------------------- |
| `bool`                       | `true` / `false`             | aucune autre écriture acceptée        |
| `int`                        | `3`                          |                                       |
| `float`                      | `2.5`                        | doit être fini                        |
| `sf::Vector2f`               | `[1.5, -2]`                  |                                       |
| `sf::Vector2i`               | `[16, 16]`                   |                                       |
| `sf::Angle`                  | `90`                         | en degrés                             |
| `sf::Time`                   | `0.25`                       | en secondes                           |
| `sf::Time[N]`                | `[0.1, 0.2]`                 | au plus N valeurs, le reste vaut 0    |
| `sf::Color`                  | `[255, 0, 0]` / `[r, g, b, a]` | composantes 0 à 255, alpha 255 par défaut |
| `sf::IntRect`                | `[left, top, width, height]` |                                       |
| `std::string`                | `"Jouer"`                    | scalaire UTF-8                        |
| enum (avec table de noms)    | `ping_pong`                  | voir ci-dessous                       |
| masque d'enum (`uint32_t`)   | `[player, enemy]`            | voir ci-dessous                       |
| `Handle<XxxComponent>`       | `self` ou id d'entité        | voir ci-dessous                       |
| `AssetHandle<T>` / `SoftAsset<T>` | chemin du fichier       | le type d'asset doit correspondre     |
| `std::unique_ptr<Base>`      | mapping avec `type:`         | voir ci-dessous                       |
| `BindableValue<T>`           | valeur, ou `{source: nom}`   | voir ci-dessous                       |
| `UICommandList`              | `{command: nom, params: [...]}` ou liste | voir [ui.md](ui.md#commandes) |
| `std::unique_ptr<UICommandList>` | comme `UICommandList`    | créé seulement si le champ est présent |

## Enums et masques

Un enum est lu par son nom grâce à une table `EnumName<E>` :

```cpp
constexpr zorynth::EnumName<zorynth::AnimationMode> ModeNames[] = {
    {"once", zorynth::AnimationMode::Once},
    {"loop", zorynth::AnimationMode::Loop},
    {"ping_pong", zorynth::AnimationMode::PingPong},
};

visitor.Field("mode", Mode, ModeNames);
```

Un nom inconnu donne une erreur qui liste les valeurs attendues.

Avec un `std::uint32_t` à la place de la valeur, la même table décrit un
masque de bits (`1u << valeur`) écrit comme une liste de noms. La liste
remplace entièrement les bits nommés. Exemple : `blocks` / `overlaps` des
colliders avec `physics::CollisionChannelNames`.

## Références de component

Un champ `Handle<T>` (T dérivé de `Component`) se remplit avec le nom d'une
entité ; le lecteur y cherche l'unique component de type `T` :

- `self` : l'entité qui porte le component (entity assets et scènes) ;
- un id d'entité : seulement dans une scène (voir [assets.md](assets.md)).

Erreur si l'entité visée n'a aucun component de ce type, ou en a plusieurs.

```yaml
SpriteComponent: {transform: self}
FollowTargetComponent: {transform: self, target: player}
```

## Références d'asset

Un champ `AssetHandle<T>` ou `SoftAsset<T>` prend le chemin complet de
l'asset, tel qu'il apparaît dans le catalogue. `AssetHandle` charge l'asset à
la lecture, `SoftAsset` ne garde que la clé. Cela vaut pour tous les types du
catalogue, polices comprises (`AssetHandle<FontAsset>` : `assets/fonts/x.ttf`).

```yaml
AnimationComponent: {sprite: self, animation: assets/animations/knight_walk.animation.yaml}
```

## Types polymorphes

Un champ `std::unique_ptr<Base>` est un mapping dont la clé `type` choisit la
classe concrète, les autres clés étant les champs de cette classe :

```yaml
ContactDamageComponent:
  collider: self
  target_channel: enemy
  damage: {type: DirectDamage, amount: 10}
```

- `Base` déclare `virtual void Describe(FieldVisitor &) = 0;`.
- Chaque classe concrète, constructible par défaut, s'enregistre dans son
  `.cpp` :

  ```cpp
  REGISTER_POLYMORPHIC(Damage, DirectDamage);
  ```

  La macro (`src/core/PolymorphicType.h`) enregistre la classe sous son
  nom.

- `type` peut être omis si la valeur a déjà un type (par exemple défini dans
  un fichier `parent:`) : seuls les champs sont alors relus.

## Valeurs liables

Un champ `BindableValue<T>` (voir
[data-sources.md](data-sources.md#valeur-liable-bindablevaluet)) accepte trois
écritures :

```yaml
string: "Jouer"
string: {source: player.name}
string: {source: player.level, filter: level_label}
texture: {source: demo.animation, field: texture}
```

- une valeur brute, écrite comme un champ `T` ;
- `{source: nom}` : une data source déclarée par nom, du type `T` ;
- `{source: nom, filter: nom}` : la source passe par un filtre enregistré par
  nom, qui prend le type de la source et donne `T` ;
- `{source: nom, field: nom}` : la source contient un data asset, et on lit ce
  champ de l'asset (voir
  [data-sources.md](data-sources.md#extraire-un-champ)) ; `filter` peut
  s'ajouter, il s'applique alors au champ.

Source, champ ou filtre inconnu, type qui ne correspond pas, filtre à plusieurs
paramètres ou clé inconnue : erreur à la lecture, donc dès `--validate`.

## Messages d'erreur

Toute erreur de lecture est fatale et indique `fichier:ligne:colonne: raison`,
suivie de `while reading fichier:ligne:colonne, near field '...'` quand elle
survient pendant un `Describe`. Lancer `make` (ou `./bin/zorynth --validate`)
suffit pour vérifier tous les fichiers.

## Modifier et écrire un fichier

`YamlDocument` (`src/yaml/YamlDocument.h`) peut aussi modifier un document
chargé puis l'écrire, pour les éditeurs. `TryLoad(chemin)` charge sans
`Fatal` : faux si le fichier est illisible ou invalide, avec le message dans
`GetError()` (`Load` appelle `TryLoad` et termine en `Fatal` sur cette
erreur).

```cpp
YamlDocument document;
document.Load("assets/ui/x.ui.yaml");
const YamlNode bar = document.GetRoot().Find("children").Find("bar");
document.SetScalarValue(bar, "progress", "0.75");
document.RemoveKey(bar, "fill_color");
document.Save("assets/ui/x.ui.yaml");
```

- `SetScalar(scalaire, valeur)` remplace la valeur d'un scalaire.
- `SetScalarValue(mapping, clé, valeur)` remplace la valeur de la clé, ou
  l'ajoute à la fin du mapping.
- `AddMapping(mapping, clé)` et `AddSequence(mapping, clé)` ajoutent (ou
  remplacent) une valeur vide sous la clé et la renvoient ;
  `AppendScalar(séquence, valeur)` ajoute un élément à une séquence.
- `RemoveKey(mapping, clé)` et `RemoveItem(séquence, index)` retirent une
  valeur ; un `YamlNode` vers une valeur retirée ne doit plus être utilisé.
- `Save(chemin)` écrit le document (`TrySave` : sans `Fatal`, faux avec le
  message dans `GetError()` si le fichier ne peut pas être écrit) ; l'ordre des clés et le style des
  collections (`{...}`, `[...]`) sont conservés, pas les commentaires ni la
  mise en forme exacte. Les guillemets ne sont ajoutés que si nécessaire.
- `FormatInline(nœud)` renvoie le texte YAML d'une valeur sur une ligne
  (`[0, 16]`, `{source: demo.progress}`, `"Demo UI"`).
  `SetValueFromText(mapping, clé, texte)` remplace la valeur de la clé (ou
  l'ajoute à la fin) par le YAML lu dans le texte, en gardant la place de la
  clé ; elle renvoie faux, sans rien changer, si le texte n'est pas
  exactement un document YAML valide (texte vide compris).
- Un nœud d'un autre document, ou d'un genre qui ne correspond pas à
  l'opération (par exemple `SetScalar` sur un mapping), est refusé (Fatal).
