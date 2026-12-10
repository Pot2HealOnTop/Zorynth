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

## Aura (`AuraVisualComponent`)

`AuraVisualComponent` (`src/components/AuraVisualComponent.h`) dessine une
aura avec un shader (`assets/shaders/aura.frag`) sur un carré de côté
`2 × radius` : une onde part du centre vers le bord, et du bruit rend le bord
bosselé et l'intérieur irrégulier. Le bord s'estompe.

| Champ         | Rôle                                                     |
| ------------- | -------------------------------------------------------- |
| `shader`      | `assets/shaders/aura.frag` (obligatoire)                 |
| `radius`      | rayon en pixels (> 0)                                    |
| `color`       | couleur, alpha compris                                   |
| `pulse_speed` | ondes par seconde (1 par défaut, 0 : pas d'onde)         |
| `noise`       | 0 (cercle net) à 1 (très irrégulier), 0,5 par défaut     |
| `pixel_size`  | taille des pixels de l'effet (3 par défaut, comme `texel_size`) |

Uniforms reçus par le shader : `time`, `color`, `pulseSpeed`, `noiseAmount`,
`cellCount` (`radius / pixel_size`). `DamageAuraComponent` (champ `visual`)
impose le rayon et cache l'aura quand elle est inactive. Les coordonnées de texture du carré vont
de `(-1, -1)` à `(1, 1)`, le centre est en `(0, 0)`.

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

### Secousses de caméra (`*.camera_shake.yaml`)

`CameraShake` (`src/assets/CameraShake.h`) est un data asset
(`CameraShakeAsset`) qui décrit une secousse, appliquée par
`CameraManager::Shake` par-dessus la pose active :

| Champ       | Rôle                                                   |
| ----------- | ------------------------------------------------------ |
| `zoom`      | zoom ajouté au début (`0.08` = +8 %)                   |
| `amplitude` | déplacement maximum en pixels                          |
| `frequency` | oscillations par seconde (10 par défaut)               |
| `duration`  | durée (0,1 s par défaut), l'effet s'atténue jusqu'à 0  |

```yaml
# assets/camera_shakes/knight_hit.camera_shake.yaml
zoom: 0
amplitude: 12
frequency: 10
duration: 0.3
```

Une secousse en cours n'est remplacée que par une secousse au moins aussi
forte (`zoom + amplitude`). Components qui en déclenchent (champ `shake`) :
`CameraKickOnDamagedComponent` (coup reçu, voir [combat.md](combat.md)) et
`CameraShakeOnSlashComponent` (coup d'arme).

## Particules (`*.particle.yaml`)

`ParticleEffect` (`src/assets/ParticleEffect.h`) est un data asset
(`ParticleEffectAsset`) qui décrit une gerbe de particules :

| Champ      | Rôle                                                      |
| ---------- | --------------------------------------------------------- |
| `count`    | particules par émission, de 1 à `MaxCount` (64)           |
| `speed`    | vitesse initiale                                          |
| `spread`   | angle d'ouverture autour de la direction (360 par défaut) |
| `lifetime` | durée de vie (> 0)                                        |
| `drag`     | freinage (0 : aucun)                                      |
| `jitter`   | amplitude en pixels d'un frémissement propre à chaque particule (0 : aucun) |
| `colors`   | liste de `{color: [r, g, b]}` (au plus 4) : chaque particule en prend une ; remplace `color` |
| `emit_radius` | les particules naissent dans un disque de ce rayon autour du point d'émission (0 : au point) |
| `jitter_frequency` | oscillations par seconde du frémissement (4 par défaut) |
| `size`     | taille en pixels (> 0)                                    |
| `color`    | couleur                                                   |
| `z_order`  | ordre de dessin (voir plus haut)                          |

```yaml
# assets/particles/fire.particle.yaml
count: 3
speed: 50
spread: 60
lifetime: 0.6
drag: 4
size: 5
color: [255, 130, 30]
z_order: 3
```

- Émettre : `context.Particles.Emit(effet, position, direction)`
  (`ParticleManager`, un par `World`). Les particules partent sur `spread`
  centré sur la direction (vers la droite si elle est nulle), à une vitesse
  entre une fraction de `speed` et `speed`.
- Le `ParticleManager` crée un `ParticleBatchComponent` par effet (au plus
  `MaxEffects` (32) effets différents), qui garde au plus `MaxParticles`
  (1024) particules. Chaque particule n'est écrite qu'une fois dans un
  `sf::VertexBuffer` à son émission ; son mouvement et sa disparition sont
  calculés par le vertex shader `assets/shaders/particles.vert`.
- `ParticleEmitterComponent` (`transform`, `effect`, `interval`, `direction`)
  émet un effet à intervalle régulier à la position d'un `Transform`. Le champ
  optionnel `core` émet en plus un second effet au même endroit : les
  projectiles s'en servent pour leur tête (`*_core`) : de petites particules
  de plusieurs couleurs, nées dans un disque (`emit_radius`), qui frémissent
  et vivent 0,14 s, pour une boule crépitante devant la traînée.
- Beaucoup de components acceptent un champ `particles` (dégâts sur la durée,
  éclairs, explosions…, voir [combat.md](combat.md)).

