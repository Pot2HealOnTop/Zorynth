# Rendu et caméra

## RenderManager

`RenderManager` (`src/core/RenderManager.h`, un par `World`, accessible via
`context.Renderer`) garde la liste des `RenderableComponent` enregistrés,
triée par `z_order` croissant : les plus petits sont dessinés en premier,
donc en dessous. Changer le `z_order` d'un renderable marque la liste à
retrier au prochain rendu ; les handles devenus invalides sont retirés.

`World::Render` applique d'abord la caméra (`CameraManager::Apply`), puis
dessine tous les renderables.

## RenderableComponent

Base abstraite de tout ce qui se dessine (`SpriteComponent`,
`CircleShapeComponent`…). Elle est aussi un `sf::Drawable`.

- `Initialize` / `CleanUp` sont `final` : ils enregistrent et désinscrivent le
  component auprès du `RenderManager`. Une classe dérivée met sa logique dans
  `Initialize_impl` / `CleanUp_impl`.
- Une classe dérivée fournit `GetDrawable()` ; le dessin applique la matrice
  monde de la `Transform` (`GetDrawTransform()`, surchargeable).
- Champs YAML communs :

| Champ       | Rôle                                         |
| ----------- | -------------------------------------------- |
| `transform` | `Transform` utilisée pour placer le dessin   |
| `z_order`   | ordre de dessin (entier, 0 par défaut)       |
| `visible`   | `false` pour ne pas dessiner (`true` par défaut) |

Un component dérivé appelle `RenderableComponent::Describe(visitor)` en
premier.

## SpriteComponent

Affiche une texture (ou une zone de texture), centrée sur la transform.

| Champ            | Rôle                                                      |
| ---------------- | --------------------------------------------------------- |
| `texture`        | chemin d'une texture                                      |
| `area`           | `[left, top, width, height]`, taille nulle = texture entière |
| `texel_size`     | échelle appliquée au sprite                               |
| `palette_shader` | shader de palette swap                                    |
| `palette`        | texture de palette                                        |
| `palette_row`    | ligne de palette utilisée                                 |

```yaml
SpriteComponent:
  transform: self
  z_order: 1
  texture: <chemin d'une texture>
  texel_size: 3
```

### Palette swap

Quand `palette_shader` et `palette` sont tous deux définis, le sprite est
dessiné avec ce shader, qui reçoit les uniforms `texture`, `palette`,
`paletteSize` et `paletteRow`. Le nombre de lignes de la palette est compté
depuis le haut sur la première colonne, jusqu'au premier pixel transparent.
`SetPaletteRow(row)` change de ligne à l'exécution (`DebugPaletteSwapComponent`
le fait avec la touche `F2`, en debug).

## Caméra

- `Camera` (`src/core/Camera.h`) : une `CameraPose` (position, rotation,
  zoom) transformée en `sf::View`. Un zoom de 2 montre une zone deux fois plus
  petite.
- `CameraManager` (un par `World`, accessible via `context.Cameras`) : choisit
  la pose à appliquer à chaque frame.
- `VirtualPoseComponent` : point de vue candidat. Il s'enregistre auprès du
  `CameraManager` à son `Initialize`.

| Champ       | Rôle                                          |
| ----------- | --------------------------------------------- |
| `transform` | `Transform` dont la position et la rotation sont suivies |
| `priority`  | la pose de plus haute priorité est active     |
| `zoom`      | zoom de la pose (> 0)                         |

Fonctionnement de `CameraManager::Update` :

- la virtual pose valide de plus haute priorité devient active ; en cas
  d'égalité, la dernière enregistrée l'emporte ;
- sans virtual pose, la caméra utilise la pose par défaut
  (`SetDefaultPose`) ;
- quand une virtual pose active est remplacée (par une autre ou par la pose
  par défaut), la caméra fait un fondu (`SetBlendDuration`, 0,5 s par
  défaut) ; `SetDefaultPose` accepte sa propre durée de fondu.

Pour une caméra qui suit le joueur : une entité avec `Transform`,
`FollowTargetComponent` (cible) et `VirtualPoseComponent`.
