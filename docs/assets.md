# Assets

## Catalogue généré

Les assets ne sont pas déclarés à la main. À chaque build, le makefile compile
`tools/AssetCatalogGenerator.cpp` et l'exécute sur les dossiers d'assets. Il
produit `src/generated/AssetCatalog.h` (réécrit seulement s'il change, supprimé
par `make clean`).

Le type d'un fichier est déduit de son extension :

| Extension                           | Type C++               | Liste du catalogue          |
| ----------------------------------- | ---------------------- | --------------------------- |
| `.png` `.jpg` `.jpeg` `.bmp` `.tga` | `TextureAsset`         | `catalog::Textures`         |
| `.frag` `.vert`                     | `ShaderAsset`          | `catalog::Shaders`          |
| `.ttf` `.otf`                       | `FontAsset`            | `catalog::Fonts`            |
| `.wav` `.mp3` `.ogg` dans `assets/sfx/` | `SoundAsset`       | `catalog::Sounds`           |
| `.wav` `.mp3` `.ogg` dans `assets/music/` | `MusicAsset`     | `catalog::Musics`           |
| `.entity.yaml`                      | `EntityAsset`          | `catalog::Entities`         |
| `.scene.yaml`                       | `SceneAsset`           | `catalog::Scenes`           |
| `.ui.yaml`                          | `UIAsset`              | `catalog::UIs`              |
| `.sources.yaml`                     | `DataSourcesAsset`     | `catalog::DataSourceAssets` |
| `.animation.yaml`                   | `DataAsset<Animation>` | `catalog::Animations`       |
| `.camera_shake.yaml`                | `DataAsset<CameraShake>` | `catalog::CameraShakes`   |
| `.wave.yaml`                        | `DataAsset<EntityWave>` | `catalog::EntityWaves`     |
| `.particle.yaml`                    | `DataAsset<ParticleEffect>` | `catalog::ParticleEffects` |
| `.skill.yaml`                       | `DataAsset<Skill>`     | `catalog::Skills`           |
| `.skill_pool.yaml`                  | `DataAsset<SkillPool>` | `catalog::SkillPools`       |
| `.text_scroll.yaml`                 | `DataAsset<TextScroll>` | `catalog::TextScrolls`     |

Les sons et musiques ont les mêmes extensions : c'est leur dossier de premier
niveau (`sfx` ou `music`) qui choisit le type. Un fichier audio ailleurs n'est
pas un asset.

Les fichiers YAML doivent donc s'appeler `nom.type.yaml` : un `.yaml` au type
inconnu fait échouer le build. Seule exception : `nom.texture.yaml`, qui n'est
pas un asset mais les réglages de la texture du même nom (voir plus bas).

Règles de nommage :

- chemins en ASCII, minuscules, chiffres, `_`, `-`, `.` ;
- chaque nom de fichier et de dossier commence par une lettre.

Pour chaque fichier, le catalogue contient une `AssetDeclaration<T>` :

- **identifiant C++** : chemin relatif au dossier d'assets, sans extension, en
  PascalCase, suivi du type. Ex. `entities/knight.entity.yaml` dans le dossier
  `assets` -> `catalog::EntitiesKnightEntity` ;
- **chemin** : chemin complet depuis la racine du projet
  (`assets/entities/knight.entity.yaml`), c'est lui qu'on écrit dans le YAML ;
- **nom** : chemin relatif en snake_case (`entities_knight`) ;
- **tags** : un `AssetTag` par dossier traversé (ici `AssetTag::Entities`),
  32 dossiers distincts au maximum.

La clé (`AssetKey<T>`) est un hash FNV-1a du chemin, calculé à la compilation.

## AssetManager

`AssetManager` (`src/assets/AssetManager.h`) est possédé par `Game` et
accessible via `context.Assets` ou `World::GetAssets()`.

- `RegisterCatalog()` enregistre toutes les déclarations du catalogue.
- `RegisterFile<T>(path)` enregistre un fichier absent du catalogue (créé
  pendant l'exécution, par un éditeur par exemple) et renvoie son
  `SoftAsset<T>`. La clé est le hash du chemin, comme pour le catalogue ; le
  nom est le chemin, l'asset n'a aucun tag. Au plus `MaxRuntimeAssets` (64) ;
  un chemin non canonique ou déjà enregistré est fatal.
- `RegisterUnlistedFiles<T>(dossier, extension)` enregistre ainsi les
  fichiers du dossier (récursivement) qui finissent par l'extension et ne
  sont pas encore enregistrés (les chemins non canoniques sont ignorés), et
  renvoie leur nombre. `GetRuntimeFileCount()` et `GetRuntimeFile(index)`
  listent les fichiers enregistrés à l'exécution.
- `Load(key)` charge l'asset au premier appel et renvoie un `AssetHandle<T>`.
  Un échec de chargement est fatal (le jeu doit être lancé depuis la racine du
  projet, les chemins sont relatifs).
- `Lock(key)` renvoie un handle seulement si l'asset est déjà chargé.
- `FindByPath<T>(path)`, `FindByName<T>(name)`, `FindByTag<T>(tag, found)`
  renvoient des `SoftAsset<T>` (résultats par tag triés par chemin).
- `Reload(key)` relit le fichier de l'asset (après une modification par un
  éditeur, par exemple) et renvoie la nouvelle version : les `Load` et
  `Lock` suivants la renvoient. Les handles existants gardent l'ancienne
  version, qui reste en mémoire tant qu'elle est utilisée
  (`GetRetiredCount()`, au plus `MaxRetiredAssets` (64)) ; pour voir la
  modification, il faut redemander l'asset. Seul cet asset est relu : un
  asset qui l'utilise (`parent:`, type d'élément…) garde l'ancienne version
  jusqu'à son propre rechargement. Un fichier `*.sources.yaml` ne peut pas
  être rechargé tant que l'ancienne version est utilisée (ses sources
  seraient déclarées deux fois).
- `CollectUnused()` libère les assets, anciennes versions comprises, qui ne
  sont plus référencés par aucun `AssetHandle` (appelé au `CleanUp` du jeu).

```cpp
const AssetHandle<EntityAsset> knight =
    context.Assets.Load(catalog::EntitiesKnightEntity.GetKey());
```

## AssetHandle et SoftAsset

- `AssetHandle<T>` : référence forte, compte les utilisations de l'asset
  (`AddUse` / `RemoveUse`). Accès en lecture seule (`const T &`). Tant qu'un
  handle existe, `CollectUnused` ne libère pas l'asset.
- `SoftAsset<T>` : simple clé, ne charge rien et ne retient rien.
  `Load(assets)`, `Lock(assets)`, `IsLoaded(assets)` pour obtenir un handle
  quand on en a besoin.

Les deux peuvent être des champs de component décrits en YAML : on écrit le
chemin du fichier (voir [format-yaml.md](format-yaml.md)).

## Réglages des textures

Par défaut une texture n'est ni répétée ni lissée. Pour changer ses réglages,
on pose à côté de l'image un fichier compagnon du même nom en
`.texture.yaml`, lu par `TextureAsset::Load` :

```yaml
# assets/textures/grass_tile_64.texture.yaml, pour grass_tile_64.png
repeated: true
smooth: false
mipmap: false
```

Tous les champs sont optionnels (`TextureSettings` dans
`src/assets/TextureAsset.h`). Un réglage vaut pour toute la texture, donc pour
tous les sprites qui l'utilisent. Le générateur du catalogue refuse un fichier
de réglages sans image du même nom.

## Polices

Un fichier `.ttf` ou `.otf` donne un `FontAsset` (`src/assets/FontAsset.h`),
qui ouvre la police avec `sf::Font::openFromFile` ; `GetFont()` renvoie le
`sf::Font`. Le lissage est désactivé (`setSmooth(false)`) pour garder les
polices bitmap nettes en pixel art. Une police est soumise à sa propre
licence : l'ajouter au dépôt avec son fichier de licence.

Polices du jeu (`assets/fonts/`) :

- `alagard.ttf` : Alagard, par Hewett Tsoi, libre de droits avec crédit de
  l'auteur (`alagard_licence.md`). Police du jeu. Elle ne contient que
  l'ASCII imprimable et `¢ £ ¥ €` : **aucun accent ni caractère peu commun
  dans un texte affiché au joueur** (voir
  [skills.md](skills.md#texte-affiché-au-joueur--ascii-uniquement)).
- `roboto_regular.ttf`, `roboto_bold.ttf` : Roboto, par Christian Robertson
  (Google), licence Apache 2.0 (`roboto_licence.md`). Police de l'éditeur : accents
  acceptés.

## Sons et musiques

Les fichiers audio sont stockés en Git LFS (voir le readme).

- `SoundAsset` (`src/assets/SoundAsset.h`) charge tout le son en mémoire
  (`sf::SoundBuffer`, `GetBuffer()`) : effets courts de `assets/sfx/`.
- `MusicAsset` (`src/assets/MusicAsset.h`) vérifie au chargement que le
  fichier s'ouvre (`sf::InputSoundFile`) et garde son chemin (`GetPath()`) :
  la musique est lue en streaming par le music manager.

## Data assets

`DataAsset<T>` (`src/assets/DataAsset.h`) charge un struct `T` depuis un
fichier YAML : `T` doit être constructible par défaut et avoir une méthode
`Describe(FieldVisitor &)`. La racine du fichier contient directement les
champs. Le contenu est lu via `GetValue()`.

Exemple : `using AnimationAsset = DataAsset<Animation>;`
(`src/assets/Animation.h`), fichiers `*.animation.yaml`. Les autres data
assets sont décrits avec leur système :

| Data asset                       | Documentation                                        |
| -------------------------------- | ---------------------------------------------------- |
| `*.camera_shake.yaml`            | [rendu-et-camera.md](rendu-et-camera.md)             |
| `*.particle.yaml`                | [rendu-et-camera.md](rendu-et-camera.md)             |
| `*.wave.yaml`                    | [vagues-et-tirs.md](vagues-et-tirs.md)               |
| `*.skill.yaml`, `*.skill_pool.yaml` | [skills.md](skills.md)                            |
| `*.text_scroll.yaml`             | [ui.md](ui.md)                                       |

Les data assets supportent l'héritage `parent:` (voir plus bas).

Ajouter un nouveau type de data asset demande de l'ajouter dans `AssetTypes`
de `tools/AssetCatalogGenerator.cpp` (classe, header, suffixe, nom de liste,
extension), puis de brancher la nouvelle liste du catalogue dans
`AssetManager::RegisterCatalog` et `AssetValidator::ValidateCatalog`.

## Entity assets (`*.entity.yaml`)

Un entity asset décrit les components d'une entité. Seules trois clés sont
acceptées à la racine : `components`, `debug_components` (voir
[Components de debug](#components-de-debug)) et `parent`.

```yaml
components:
  Transform: {}
  CircleColliderComponent:
    transform: self
    radius: 16
  HealthComponent: {max_health: 50, health: 50}
```

- Chaque clé de `components` est le nom d'enregistrement d'un component
  (`ComponentRegistration`), chaque valeur un mapping de ses champs (`{}` si
  aucun).
- Dans un entity asset, une référence de component ne peut viser que l'entité
  elle-même : `self`.
- Spawn en C++ : `world.Spawn(assetHandle)`.

### Héritage `parent:`

```yaml
parent: assets/entities/enemy.entity.yaml
components:
  HealthComponent: {max_health: 200}
```

- `parent` est le chemin d'un fichier du même type (même suffixe).
- Les fichiers sont appliqués du plus ancien ancêtre au fichier lui-même :
  l'enfant ajoute des components et écrase les champs qu'il redéfinit.
- Profondeur maximale `YamlHierarchy::MaxDepth` (8), les cycles sont
  détectés.

### Components de debug

`debug_components` a le même format que `components`, mais n'existe qu'en
debug (define `ZORYNTH_DEBUG`, voir [Input](input.md#actions-de-debug-actiondebug)) :

- en debug, la section est vérifiée et appliquée juste après `components` du
  même fichier (ou de la même entrée de scène), donc elle peut ajouter des
  components et écraser des champs ;
- en release, elle est ignorée sans être lue : ses components peuvent ne pas
  exister dans le binaire. Une erreur dedans n'est donc détectée que par la
  validation de `make debug`.

```yaml
components:
  SpriteComponent: {transform: self, texture: assets/textures/knight_sheet.png}
debug_components:
  DebugPaletteSwapComponent: {sprite: self}
```

## Scene assets (`*.scene.yaml`)

Une scène a trois clés racines : `entities`, la liste de ses entités, `ui`
(optionnelle), le chemin de l'UI asset empilé comme premier écran de son
`UIRoot` (voir [ui.md](ui.md#ordre-dans-la-boucle)), et `music`
(optionnelle), la musique vers laquelle elle passe en fondu au démarrage
(voir [audio.md](audio.md#musique-du-jeu)). Chaque entrée
d'`entities` est un id unique dans toute la scène (minuscules, chiffres, `_`) et
accepte quatre clés :

- `entity` : chemin d'un entity asset à utiliser comme base ;
- `components` : components ajoutés ou champs écrasés par rapport à l'entity
  asset ;
- `debug_components` : pareil, en debug seulement (voir
  [Components de debug](#components-de-debug)) ;
- `children` : entités enfants, même format, attachées à leur parent par leur
  `Transform` (le parent et l'enfant doivent en avoir un ; la transform de
  l'enfant devient locale au parent).

Une entrée qui contient `folder: true` est un dossier : elle ne crée aucune
entité et n'accepte que `children`. Ses enfants sont rangés dessous dans
l'éditeur mais spawnés comme s'ils étaient déclarés à la place du dossier
(attachés au parent du dossier s'il y en a un). Le nom d'un dossier suit les
mêmes règles qu'un id d'entité.

```yaml
entities:
  enemies:
    folder: true
    children:
      close_range_enemy:
        entity: assets/entities/close_range_enemy.entity.yaml
```

```yaml
ui: assets/screens/hud.ui.yaml
entities:
  player:
    entity: assets/entities/knight.entity.yaml
    components:
      Transform: {position: [100, 100]}
  camera:
    components:
      Transform: {}
      FollowTargetComponent: {transform: self, target: player}
      VirtualPoseComponent: {transform: self}
```

Le spawn d'une scène se fait en deux passes : toutes les entités sont créées
avec leurs components, puis les champs sont appliqués. Une référence de
component peut donc viser `self` ou l'id de n'importe quelle entité de la
scène, même déclarée plus loin.

La scène chargée au démarrage est `catalog::ScenesMenuScene` (le menu
principal, dont « Jouer » charge `main.scene.yaml`)
(`Scene::Initialize`).

## UI assets (`*.ui.yaml`)

Un UI asset (`src/assets/UIAsset.h`) décrit un arbre d'éléments d'UI (voir
[ui.md](ui.md)). La racine du fichier décrit l'élément sur lequel l'asset est
appliqué (en pratique un écran) : ses champs, et ses enfants sous
`children`.

```yaml
modal: true
children:
  panel:
    type: UIPanel
    anchor_min: [0.5, 0.5]
    anchor_max: [0.5, 0.5]
    pivot: [0.5, 0.5]
    size: [300, 200]
    children:
      title: {type: UIText, string: "Pause", font: assets/fonts/alagard.ttf}
      resume: {type: UIButton, size: [120, 32]}
```

- `children` est un mapping d'ids d'éléments, dans l'ordre d'ajout (donc de
  dessin et de mise en page). Un id est unique dans tout le fichier
  (minuscules, chiffres, `_`). Au plus `UIElement::MaxChildren` enfants par
  élément et `UILayout::MaxElements` (256) éléments en tout.
- Chaque enfant a un `type` : le nom d'enregistrement de l'élément
  (`UIElementRegistration`) ou le chemin d'un UI asset (voir
  [Éléments en YAML](#éléments-en-yaml)). Les autres clés sont ses champs
  (`Describe`), plus `children` et `sources`.
- `sources` (sur n'importe quel élément, racine comprise) déclare des data
  sources locales à l'élément, visibles de lui et de ses descendants (voir
  [data-sources.md](data-sources.md#sources-locales-de-lui)).
- `ApplyTo(element, assets)` lit les champs de la racine dans `element`, puis
  crée les enfants (`AddChild`), leur donne leur id comme nom (`SetName`) et
  lit leurs champs, récursivement. En pratique on passe par
  `UIRoot::PushScreen(layout, assets)` (voir [ui.md](ui.md#pile-décrans)).
- Héritage `parent:` sur la racine, comme les entity assets (voir
  [Héritage `parent:`](#héritage-parent)) : les fichiers sont fusionnés du
  plus ancien ancêtre au fichier lui-même, élément par élément.
  - Un champ redéfini écrase celui du parent ; une liste redéfinie
    (commandes…) remplace tout son contenu, sans fusion.
  - `sources` fusionne par nom : redéclarer une source la remplace (à sa
    place d'origine), une nouvelle s'ajoute à la fin.
  - `children` fusionne par id : un id déjà déclaré par un parent reprend
    ses champs et ses enfants, sans `type` (il ne change pas) et au même
    endroit de l'arbre ; un nouvel id s'ajoute à la fin de son parent.
  - `parent` n'est accepté qu'à la racine.

```yaml
parent: assets/screens/base_menu.ui.yaml
modal: false
sources:
  menu.title: {type: string, value: "Options"}
on_cancel: {command: close_screen, params: [self]}
children:
  panel:
    children:
      title: {font: assets/fonts/alagard.ttf}
      options: {type: UIButton}
```

### Éléments en YAML

Un UI asset peut servir de type d'élément : `type: chemin/vers/x.ui.yaml`.
L'élément créé est une racine d'asset (ses ids ne sont visibles que de
lui, voir [ui.md](ui.md#uielement)) ; deux instances d'un même asset sont
indépendantes (chacune a ses propres sources locales).

```yaml
# assets/ui/labeled_bar.ui.yaml
type: UIPanel
sources:
  bar.value: {type: float, value: 0.5}
  bar.label: {filter: percent, params: [bar.value]}
children:
  fill: {type: UIProgressBar, progress: {source: bar.value}}
  label: {type: UIText, string: {source: bar.label}}
```

```yaml
children:
  health: {type: assets/ui/labeled_bar.ui.yaml}
  mana:
    type: assets/ui/labeled_bar.ui.yaml
    size: [200, 24]
    sources:
      bar.value: {type: float, value: 0.25}
    children:
      label: {font: assets/fonts/alagard.ttf}
      icon: {type: UIPanel}
```

- La racine de l'asset peut déclarer `type` : la classe C++ de l'élément
  créé (un nom enregistré, pas un chemin), `UIElement` sinon. Seul le
  premier ancêtre d'une chaîne `parent:` la déclare, les autres en
  héritent.
- `Instantiate(parent, assets)` crée l'élément de ce type sous `parent` puis
  lui applique l'asset. `ApplyTo` sur un élément d'un autre type est
  `Fatal` : un asset avec un `type` de racine autre qu'un écran ne peut pas
  être empilé comme écran.
- L'instance (l'endroit où on l'utilise) est un niveau de plus après ceux
  de l'asset, avec les règles de l'héritage `parent:` : champs de la racine
  écrasés, listes remplacées, `sources` par nom, `children` par id (un id
  de l'asset sans `type`, un nouvel id avec). Si l'écran qui l'utilise
  hérite d'un autre, ses surcharges de l'instance s'ajoutent à leur tour.
- Comme dans un fichier enfant, les ids d'une surcharge d'instance et `self`
  désignent l'intérieur de l'élément : les éléments de l'écran qui
  l'utilise n'y sont pas visibles.
- `pass: {nom chez lui: source}` remplace des sources déclarées à la racine
  de l'asset par des sources de l'endroit où on l'utilise (une source
  locale d'un ancêtre ou une source globale), comme `PassSource` (voir
  [data-sources.md](data-sources.md#sources-passées-par-le-créateur)).
  `pass` fusionne par nom entre les niveaux de l'instance. Un nom que
  l'asset ne déclare pas à sa racine, une source inconnue ou d'un autre
  type est `Fatal` à l'application de l'asset (donc dès la validation).
  Les noms sont résolus à l'`Initialize` de l'élément
  (`PassSourceByName`), dans la portée de son parent.

```yaml
sources:
  menu.volume: {type: float, value: 0.5}
children:
  volume: {type: assets/ui/labeled_bar.ui.yaml, pass: {bar.value: menu.volume}}
  health: {type: assets/ui/labeled_bar.ui.yaml, pass: {bar.value: player.health_ratio}}
```

- Exemples : `assets/ui/labeled_bar.ui.yaml` et
  `assets/ui/text_button.ui.yaml`, utilisés par l'écran de démo.
- `UILayout` (`src/assets/UILayout.h`) porte l'arbre fusionné d'un asset ;
  chaque instance a la sienne, construite au chargement de l'asset qui
  l'utilise (niveaux de l'asset utilisé puis surcharges). Au plus
  `UILayout::MaxLayers` (16) niveaux par élément.
- Un asset qui se contient lui-même, directement ou non, est refusé ;
  l'imbrication est limitée à `UIAsset::MaxNestingDepth` (16) assets.
- La validation instancie les assets qui ont un `type` de racine au lieu de
  les empiler comme écran.

## Data sources partagées (`*.sources.yaml`)

Un `*.sources.yaml` déclare des data sources globales, partagées par
plusieurs écrans d'UI, sans que le C++ les connaisse (voir
[data-sources.md](data-sources.md#sources-partagées-de-lui)). Tous sont
chargés au démarrage par `Game` (au plus `Game::MaxSharedSourceAssets`) et
restent chargés jusqu'à la fin.

## Validation

`./bin/zorynth --validate` charge toutes les textures, shaders, polices et
data assets, spawn chaque entity asset et chaque scène dans un `World`
jetable, charge les data sources partagées, puis applique chaque UI asset à un `UIScreen` d'un `UIRoot`
jetable. `make` la lance automatiquement après le build quand le binaire ou un
fichier d'asset a changé : un asset invalide fait échouer le build. Les assets
de `assets/editor/` ne sont validés que par le build éditeur (`make editor`),
le seul qui connaît leurs types (`src/editor/`). Le build éditeur valide aussi
les `*.ui.yaml` de `assets/` absents du catalogue (créés par l'éditeur depuis
le dernier build).

Les erreurs de données pointent l'emplacement exact dans le fichier :

```
[zorynth] FATAL: assets/entities/knight.entity.yaml:12:7: unknown field 'radus'
```

suivi si besoin d'une ligne de contexte `while reading fichier:ligne:col, near
field '...'`.
