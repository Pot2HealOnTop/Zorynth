# Vagues d'ennemis et tirs

## Vague (`*.wave.yaml`)

`EntityWave` (`src/assets/EntityWave.h`) est un data asset
(`EntityWaveAsset`) : des groupes d'entités et une stratégie de spawn.

```yaml
groups:
  - {entity: assets/entities/skeleton.entity.yaml, count: 8}
  - {entity: assets/entities/ice_skeleton.entity.yaml, count: 3}
strategy: {type: IntervalSpawnStrategy, interval: 0.6, count_per_spawn: 2}
```

- `groups` : au plus `EntityWave::MaxGroups` (8) ; `count` (1 par défaut,
  jamais négatif) entités de `entity`. Les groupes sont spawnés dans l'ordre.
- `strategy` : type polymorphe `SpawnStrategy` (`src/spawning/`), obligatoire.
  Elle décide combien d'entités sont dues à un instant donné, et dans quelle
  direction autour du `Transform` du spawner.

La stratégie décide quand et dans quelle direction apparaît chaque entité ; la
distance vient du spawner (`min_range` / `max_range`, voir plus bas).

| Stratégie               | Champs                      | Spawn |
| ----------------------- | --------------------------- | ----- |
| `BurstSpawnStrategy`    | aucun                       | tout d'un coup, à angles réguliers tout autour |
| `IntervalSpawnStrategy` | `interval`, `count_per_spawn` | `count_per_spawn` entités toutes les `interval`, réparties par angle d'or |

Ajouter une stratégie : une classe dérivée de `SpawnStrategy`
(`CountDueSpawns`, `ComputeSpawnAngle`), enregistrée par
`REGISTER_POLYMORPHIC(SpawnStrategy, NomDuType)`.

## WaveSpawnerComponent

`WaveSpawnerComponent` (`src/components/WaveSpawnerComponent.h`) enchaîne
une liste de vagues :

| Champ          | Rôle                                                       |
| -------------- | ---------------------------------------------------------- |
| `transform`    | `Transform` de la même entité, centre des spawns           |
| `waves`        | liste de `{wave: chemin.wave.yaml}`                        |
| `auto_advance` | lance la vague suivante dès que la précédente est vidée    |
| `auto_start`   | lance la première vague au premier `Update` (`false` par défaut) |
| `min_range`    | distance minimale d'apparition (620 par défaut : hors de l'écran de 800 × 800, même en diagonale) |
| `max_range`    | distance maximale d'apparition (800 par défaut) ; la distance est tirée au hasard entre les deux |

États : `Idle` → `Start()` → `Spawning` (les entités dues apparaissent) →
`Fighting` (tout est spawné) → vague vidée quand plus aucune entité n'est en
vie → `WaitingNextWave` (`StartNextWave()`, ou tout de suite avec
`auto_advance`) → … → `Finished` après la dernière.

- Les entités sont prises dans un `EntityPool` (`src/core/EntityPool.h`, au
  plus 128) : leur `Destroy` ne les détruit pas mais les rend au pool
  (`World::ReturnToPool`), qui les réutilise. C'est ce retour qui fait
  baisser le nombre d'ennemis en vie.
- Listeners (`IWaveListener`, `Subscribe` / `Unsubscribe`) : `OnWaveStarted`,
  `OnEntitySpawned`, `OnWaveCleared`, `OnAllWavesCleared`.

Components fournis avec, sur l'entité du spawner
(`assets/entities/wave_spawner.entity.yaml`) :

- `StartWavesOnSensedComponent` (`sensor`, `spawner`) : lance le spawner quand
  le `TargetSensorComponent` détecte une cible (le joueur s'approche) ;
- `TargetSpawnedEntitiesComponent` (`sensor`, `spawner`) : donne la cible
  détectée aux entités spawnées (`MoveTowardTargetComponent`,
  `KeepDistanceFromTargetComponent`, `ShootWhileStoppedComponent`,
  `SideAnimatorComponent`).

Dans `assets/scenes/main.scene.yaml`, le spawner est un enfant du joueur : les
vagues apparaissent autour de lui et la première part au démarrage.

```yaml
knight:
  entity: assets/entities/knight.entity.yaml
  children:
    wave_spawner:
      entity: assets/entities/wave_spawner.entity.yaml
      components:
        WaveSpawnerComponent:
          waves:
          - {wave: assets/waves/wave_01.wave.yaml}
          - {wave: assets/waves/wave_02.wave.yaml}
          # ... jusqu'à wave_10
          auto_advance: true
          auto_start: true
```

Un spawner accepte au plus `MaxWaves` (12) vagues.

### Progression

Les vagues `assets/waves/wave_01` à `wave_10` sont calées sur l'XP : chaque
ennemi lâche 1 XP et le niveau `L` demande `5 × L` XP (`knight.entity.yaml`).
La vague `k` compte `5 × k` ennemis, donc environ un niveau par vague.

| Vague | Ennemis | Nouveauté                                  |
| ----- | ------- | ------------------------------------------ |
| 1     | 5       | squelettes, en une fois                    |
| 2     | 10      | squelettes de feu, apparition progressive  |
| 3     | 15      | squelettes de glace, chauves-souris de feu |
| 4     | 20      | shadow one, chauves-souris de givre        |
| 5     | 25      | scorned, chauves-souris électriques        |
| 6     | 30      | apparition plus rapide (3 par 3)           |
| 7     | 35      | missioned one, chauves-souris volcaniques  |
| 8-10  | 40-50   | tous les ennemis, de plus en plus vite     |

### Victoire

`LoadSceneOnWavesClearedComponent` (champs `spawner`, `scene`) écoute
`OnAllWavesCleared` et charge une scène. Dans `main.scene.yaml`, il est sur le
`wave_spawner` du joueur et charge `assets/scenes/victory.scene.yaml` (écran
`assets/screens/victory.ui.yaml`, bouton « Rejouer ») après la dernière
vague : `god_mother.wave.yaml`, le boss, qui suit les 10 vagues. La vague du
boss est vidée à sa mort, ce qui lance la victoire.

Chaque vague vidée, sauf la dernière, donne aussi une offre de skill comme un
niveau (`OfferSkillOnWaveClearedComponent`, voir `skills.md`).

En plus du nombre, les ennemis se renforcent avec le niveau du joueur (voir
`ScaleWithPlayerLevelComponent` dans `combat.md`).

`DamageParentOnWaveClearedComponent` (champs `transform`, `spawner`,
`max_health_fraction`) inflige au parent, à chaque vague vidée, une part de sa
vie max (`TakeDamage`, les listeners de santé sont donc prévenus). Une phase
de boss s'en sert pour blesser le boss à chaque vague de renforts battue.

## Ennemis

Les ennemis héritent de `assets/entities/enemy_base.entity.yaml` (voir
[Héritage `parent:`](assets.md#héritage-parent)) : sprite, collider,
`MovementComponent`, santé, `DestroyOnDeathComponent`… Le comportement vient
des components ajoutés :

| Component                         | Comportement                                     |
| --------------------------------- | ------------------------------------------------ |
| `MoveTowardTargetComponent`       | fonce sur la cible                               |
| `KeepDistanceFromTargetComponent` | reste entre `min_distance` et `max_distance` de la cible |
| `ShootWhileStoppedComponent`      | s'arrête et tire (voir plus bas)                 |
| `ContactDamageComponent`          | dégâts au contact (voir [combat.md](combat.md))  |
| `DamageAuraComponent`             | aura de dégâts, pulsée avec `active_duration` / `inactive_duration` |

### Ennemis à aura

| Ennemi       | Aura                                                        |
| ------------ | ----------------------------------------------------------- |
| `shadow_one` | ténèbres (`AuraVisualComponent` noir), dégâts directs, r120 |

### Chauves-souris tireuses

Les ennemis à distance héritent de `assets/entities/dark_bat.entity.yaml`
(sprite `dark_bat_sheet.png`, palette `dark_bat_palette.png`, maintien à
distance et tir à l'arrêt). Avec `face_target: true` sur leur
`SideAnimatorComponent`, elles regardent toujours le joueur au lieu de suivre
le sens de leur déplacement. Chaque variante choisit sa ligne de palette
(`palette_row`) et son tir :

| Entité               | Ligne | Motif          | Projectile                                     |
| -------------------- | ----- | -------------- | ---------------------------------------------- |
| `fire_bat`           | 0     | 3 tirs en ligne | `bat_fire_bolt` : brûlure                     |
| `frost_bat`          | 1     | 5 tirs en arc  | `bat_frost_bolt` : gel (ralentit le joueur)    |
| `electric_bat`       | 2     | 1 tir          | `bat_electric_ball` : boule lente à aura de dégâts, ralentie tant que l'aura touche le joueur |
| `volcano_bat`        | 3     | 1 tir          | `bat_volcano_bomb` : bombe qui explose à l'impact ou en fin de course (`spawn_on_end`) |

### Missioned one

`missioned_one` est un gros ennemi lent (400 PV, collider r40, dégâts de
contact 18). Pas d'aura : `SpawnLinkedEntityComponent` lui attache
`missioned_one_blades`, un `SlashComponent` sans sprite qui vise le joueur
(`target_channels: [player]`, portée 170). Avec `combo_length: 1`, chaque
attaque est un finisher : un aller-retour devant lui qui fait saigner
(`BleedDamage`), toutes les 1,8 s. Ses stats (dont le scaling) sont
celles du missioned one, trouvées en remontant les transforms.

### Angel knights

`angel_knight` est un chevalier ennemi (sprite du knight en `palette_row: 2`,
`KnightAnimatorComponent`, 350 PV) qui fonce sur sa cible. Il porte une arme
ultime tirée au hasard : `SpawnLinkedEntityComponent` accepte une liste
`random_entities` (`{entity: ...}`, 8 au plus) et en spawn une au hasard à la
place de `entity`. Les armes `angel_greatsword`, `angel_rapier` et
`angel_saber` (avec `angel_saber_wave`) reprennent les armes ultimes avec des
dégâts réduits et visent `[player]`.

## Tirs

`ShootWhileStoppedComponent` (`src/components/ShootWhileStoppedComponent.h`) :
quand le cooldown est écoulé et la cible à moins de `range`, l'entité
s'arrête pendant `stop_duration` et tire selon `pattern`.

| Champ           | Rôle                                                   |
| --------------- | ------------------------------------------------------ |
| `transform`, `movement` | components de la même entité ; `movement` est optionnel (sans, l'entité tire sans s'arrêter de bouger) |
| `pattern`       | motif de tir (type polymorphe `ShotPattern`)           |
| `projectile`    | entity asset tiré, avec un `Transform` (souvent un `ProjectileComponent`) |
| `special_projectile`, `special_every` | toutes les `special_every` salves (0 = jamais), un tir au hasard de la salve est remplacé par `special_projectile` |
| `range`         | distance de tir (> 0)                                  |
| `cooldown`      | temps entre deux arrêts                                |
| `stop_duration` | durée de l'arrêt, au moins la durée du motif           |
| `target`        | cible, en général donnée par le spawner                |

```yaml
ShootWhileStoppedComponent:
  transform: self
  movement: self
  pattern: {type: LineShotPattern, count: 3, interval: 0.2}
  projectile: assets/entities/bat_fire_bolt.entity.yaml
  range: 420
  cooldown: 2.5
  stop_duration: 1
```

Motifs (`src/shooting/`) : chaque tir a un instant et un angle par rapport à
la direction de la cible.

| Motif             | Champs              | Tirs |
| ----------------- | ------------------- | ---- |
| `LineShotPattern` | `count`, `interval` | `count` tirs vers la cible, espacés de `interval` |
| `ArcShotPattern`  | `count`, `arc`      | `count` tirs simultanés répartis sur `arc` degrés, centrés sur la cible |

Ajouter un motif : une classe dérivée de `ShotPattern` (`GetShotCount`,
`ComputeShotTime`, `ComputeShotAngle`), enregistrée par
`REGISTER_POLYMORPHIC(ShotPattern, NomDuType)`.

### Projectile renvoyable

`ReflectOnDamagedComponent` rend un projectile renvoyable : il lui faut un
`HealthComponent` (grosse vie, le projectile ne doit pas mourir) et un
collider sur un canal que visent les armes du joueur (`enemy`). Au premier
dégât reçu, le projectile repart en sens inverse (`ProjectileComponent::
Redirect`), vise `reflected_target_channels`, inflige `reflected_damage`,
passe son collider sur `reflected_channel` (défaut `player_projectile`, pour
ne plus être touché) et l'emitter optionnel prend `reflected_effect`. Tout est
remis à l'état d'origine au `CleanUp`, pour les pools.

```yaml
HealthComponent: {max_health: 1000000, health: 1000000}
CircleColliderComponent:
  transform: self
  radius: 12
  mobility: movable
  trigger: true
  channel: enemy
ReflectOnDamagedComponent:
  health: self
  projectile: self
  collider: self
  emitter: self
  reflected_target_channels: [boss]
  reflected_damage: 100
  reflected_effect: assets/particles/parry.particle.yaml
```

### Scorned

`scorned` a une aura verte qui empoisonne : une `BurnDamage` avec les
particules vertes `poison.particle.yaml` (r110, active 3 s / inactive 1,5 s).
Il émet en continu les gouttes de sang de `blood_drip.particle.yaml`, et
`SpawnLinkedEntityComponent` lui attache `scorned_flies` : quelques petites
particules noires qui frémissent (`jitter`) pour simuler des mouches. Les
particules ne suivent pas l'émetteur une fois émises : les mouches forment
un petit nuage qui traîne derrière lui.

## Boss

`BossPhasesComponent` découpe un boss en phases. Chaque phase est un entity
asset (souvent sans sprite) qui porte les attaques de la phase : il apparaît
comme enfant de `parent` au début de la phase et est détruit à la fin.
`until_health_ratio` est la part de vie à laquelle la phase s'arrête : la vie
du boss ne descend pas en dessous (`HealthComponent::SetMinHealth`), et
l'atteindre lance la phase suivante. La dernière phase n'a pas de plancher,
le boss peut y mourir. Les ratios doivent décroître, entre 0 et 1.

La cible donnée au boss (par `TargetSpawnedEntitiesComponent`, via
`AssignTarget` de `src/components/TargetAssignment.h`) est transmise à
chaque entité de phase.

```yaml
BossPhasesComponent:
  health: self
  parent: self
  phases:
    - {entity: assets/entities/god_mother_phase_1.entity.yaml, until_health_ratio: 0.667}
    - {entity: assets/entities/god_mother_phase_2.entity.yaml, until_health_ratio: 0.333}
    - {entity: assets/entities/god_mother_phase_3.entity.yaml}
```

### God mother

`god_mother` (sprite 128×128 en `texel_size: 3`, collider r100 lourd, 3000 PV
sans scaling) commence sur le canal `boss` : les armes du joueur ne la
touchent pas. Elle apparaît loin comme les autres ennemis puis se rapproche
lentement jusqu'à 320 px du joueur (`KeepDistanceFromTargetComponent`, sans
distance minimale : elle ne fuit pas). `BossHealthPublisherComponent` publie
`boss.health`, `boss.max_health`, `boss.health_ratio` et `boss.active`
(`src/data/BossDataSourceKeys.h`) : le HUD affiche sa barre de vie
(`boss_frame`) tant qu'elle est en vie. `SpawnLinkedEntityComponent` lui attache
`god_mother_halo`, 160 px sous son centre : une aura dorée sans dégâts
(`AuraVisualComponent` seul) et des particules `divine_motes` qui montent
vers le ciel.

| Phase | Jusqu'à | Entité | Contenu |
| ----- | ------- | ------ | ------- |
| 1 | 2/3 de vie | `god_mother_phase_1` | salves de 5 `holy_light_orb` en arc ; une salve sur 3, un tir est un `parry_light_orb` violet. Frappé par le joueur, il repart vers le boss (`ReflectOnDamagedComponent`, 260 dégâts : 4 renvois) |
| 2 | 1/3 de vie | `god_mother_phase_2` | 3 vagues d'angel knights (1, 1, puis 2) autour du boss ; chaque vague battue retire 12 % de sa vie (`DamageParentOnWaveClearedComponent`) |
| 3 | mort | `god_mother_phase_3` | le boss passe sur `enemy` (`OverrideParentChannelComponent`) ; salves de 9 tirs, `holy_aura_zone` près du joueur toutes les 2,5 s (3,5 s de vie), slash de lumière si le joueur reste 1,5 s à moins de 220 px (`god_mother_light_slash`) |

## Autres spawns

`SpawnPeriodicallyComponent` (`transform`, `entity`, `interval`) spawn
`entity` à la position du `Transform` toutes les `interval` (modifié par la
stat `spawn_interval`, voir [combat.md](combat.md#stats)) : bombes du joueur
par exemple. Avec une `target` (donnée comme aux ennemis, par
`AssignTarget`), l'entité apparaît plutôt à une position au hasard dans un
disque de rayon `target_radius` autour de la cible : zones d'aura du boss
autour du joueur.

`DestroyAfterDelayComponent` (`delay`) détruit son entité après `delay` :
durée de vie d'une zone d'aura par exemple.
