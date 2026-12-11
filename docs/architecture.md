# Architecture générale

## Vue d'ensemble

```
main ─> Game ─┬─ sf::RenderWindow
              ├─ InputManager
              ├─ AssetManager
              ├─ DataSourceRegistry
              └─ Scene ── World ─┬─ ZObjectRegistry
                                 ├─ RenderManager
                                 ├─ PhysicsManager
                                 ├─ CameraManager
                                 ├─ ParticleManager
                                 └─ entités (OwningHandle<Entity>)
```

- `main` (`src/main.cpp`) lance le jeu, ou la validation des assets avec
  `--validate` (voir [assets.md](assets.md)).
- `Game` possède la fenêtre, l'`InputManager`, l'`AssetManager`, le
  `DataSourceRegistry` et la `Scene`.
- `Scene` possède un `World` et le remplit au démarrage à partir de la scène
  de départ que `main` donne à `Game` : `catalog::ScenesMenuScene` (menu
  principal), ou `catalog::ScenesEditorScene` dans le build éditeur
  (`ZORYNTH_EDITOR`).
- `World` possède les entités et les managers qui ont besoin d'elles (rendu,
  physique, caméra), ainsi que le `ZObjectRegistry` dans lequel vivent entités
  et components.

## Boucle Initialize / Update / Render / CleanUp

Chaque niveau expose les mêmes étapes et les délègue au niveau inférieur.

1. `Game::Initialize` crée la fenêtre, enregistre le catalogue d'assets
   (`AssetManager::RegisterCatalog`) puis appelle `Scene::Initialize`, qui
   spawn la scène principale, appelle `World::Initialize`, puis
   `UIRoot::Initialize` et empile le premier écran de la scène (champ `ui`).
2. `Game::Update` boucle tant que la fenêtre est ouverte :
   - traite les événements SFML (fermeture) ;
   - `InputManager::Update` ;
   - `Scene::Update` -> `UIRoot::Update` (voir [ui.md](ui.md)) puis
     `World::Update` ;
   - `clear`, `Scene::Render` -> `World::Render` puis `UIRoot::Render`,
     `display`.
3. `Game::CleanUp` appelle `Scene::CleanUp` (`UIRoot::CleanUp` puis
   `World::CleanUp`) puis `AssetManager::CollectUnused`.

Ordre dans `World::Update` :

1. en debug, bascule de l'affichage debug de la physique (action
   `ToggleDebugPhysics`) ;
2. si le world est en pause (`SetPaused`, commandes `pause_world` /
   `resume_world`), rien d'autre ;
3. `Update` de chaque entité non marquée pour destruction ni endormie (entité
   rendue à un pool, voir [vagues-et-tirs.md](vagues-et-tirs.md)) ;
4. `PhysicsManager::Step` puis `DispatchEvents` ;
5. destructions en attente (`FlushDestroy`) puis spawns en attente
   (`FlushSpawn`) ;
6. `CameraManager::Update`.

`World::Render` applique la caméra, dessine les renderables, puis la debug
physique si elle est activée.

## GameContext

`GameContext` (`src/core/GameContext.h`) est recréé à chaque frame par
`Game::CreateContext` et passé à tous les `Initialize` / `Update` /
`CleanUp`. Il donne accès à :

| Champ         | Contenu                                      |
| ------------- | -------------------------------------------- |
| `ElapsedTime` | `sf::Time` écoulé depuis la frame précédente |
| `Renderer`    | `RenderManager` du world                     |
| `Input`       | `InputManager`                               |
| `Physics`     | `PhysicsManager` du world                    |
| `Cameras`     | `CameraManager` du world                     |
| `Assets`      | `AssetManager`                               |
| `DataSources` | `DataSourceRegistry` (voir [data-sources.md](data-sources.md)) |
| `Scenes`      | `SceneLoader` : changement de scène différé  |
| `Time`        | `TimeScaler` : ralenti temporaire            |
| `Commands`    | `CommandQueue` : commandes globales en attente (voir [ui.md](ui.md#commandes)) |
| `Random`      | `RandomGenerator` du jeu                     |
| `Particles`   | `ParticleManager` du world (voir [rendu-et-camera.md](rendu-et-camera.md#particules-particleyaml)) |
| `Sounds`      | `SoundManager` du jeu (voir [audio.md](audio.md)) |
| `Music`       | `MusicManager` du jeu (voir [audio.md](audio.md)) |

Un component n'a donc pas besoin de stocker de pointeur vers les managers : il
les récupère dans le contexte reçu.

## Erreurs

Les erreurs de programmation et de données passent par `Fatal(message)`
(`src/core/Fatal.h`) : le message est affiché sur `stderr` avec l'emplacement
dans le code, puis le programme s'arrête (`abort`). Les objets qui héritent de
`FatalContext` (par exemple le lecteur YAML) ajoutent leur contexte au message.
Les objets qui héritent de `FatalListener` (au plus 8) sont prévenus
(`OnFatal`) juste avant l'arrêt, une seule fois, pour sauver ce qui peut
l'être ; un `Fatal` pendant `OnFatal` ne les rappelle pas.

## Capacités fixes

Aucune collection dynamique : chaque système a une capacité maximale déclarée
en `static constexpr` (`World::MaxEntities`, `Entity::MaxComponents`,
`RenderManager::MaxRenderables`, `AssetManager::MaxAssets`…). Dépasser une
capacité déclenche un `Fatal`.

## Code de debug

Les outils de debug (actions F1–F3, dessin debug de la physique, écran de démo
de l'UI, `DebugPaletteSwapComponent`, triches F5–F8 de `DebugCheatComponent`, F9 de `DebugSkipWavesComponent`) n'existent que dans le build debug, pour
qu'on ne puisse pas les réactiver en modifiant le binaire release :

- `make debug` ajoute le define `ZORYNTH_DEBUG` ;
- `make editor` construit l'éditeur (`bin/zorynth-editor`) : comme
  `make debug`, plus le define `ZORYNTH_EDITOR` et les sources de
  `src/editor/`, absentes des autres builds. Il démarre sur la scène
  `assets/editor/main.scene.yaml` (aucune entité, écran
  `assets/editor/editor_screen.ui.yaml`) au lieu de la scène du jeu. Les
  assets de `assets/editor/` utilisent les types de `src/editor/` : seul le
  build éditeur les valide ;
- tout `.cpp` réservé au debug va dans `src/debug/`, que le makefile ne compile
  pas en release ;
- ailleurs, ce qui utilise du code de debug (include, membre, méthode, appel)
  est entre `#ifdef ZORYNTH_DEBUG` et `#endif` ;
- les components de debug sont déclarés dans `debug_components` des assets
  (voir [Components de debug](assets.md#components-de-debug)) ;
- les actions de debug sont dans `action::Debug` (voir
  [Input](input.md#actions-de-debug-actiondebug)).
