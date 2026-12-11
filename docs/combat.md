# Combat : santé, dégâts, attaques, stats

## Santé

`HealthComponent` (`src/components/HealthComponent.h`) porte les points de vie :

| Champ                    | Rôle                                               |
| ------------------------ | -------------------------------------------------- |
| `max_health`             | points de vie maximum (100 par défaut)             |
| `health`                 | points de vie au spawn                             |
| `invincibility_duration` | durée d'invincibilité après chaque coup reçu       |

- `TakeDamage(DamageEvent)` retire `Amount` et renvoie `false` si l'entité est
  morte ou invincible (le coup est ignoré). Sinon elle lance l'invincibilité,
  prévient les listeners (`OnDamaged`), puis `OnDeath` si la vie tombe à 0.
- `SetMinHealth` pose un plancher : la vie ne descend pas en dessous (0 par
  défaut, remis à 0 au `CleanUp`). Les phases de boss s'en servent pour ne
  jamais sauter une phase.
- `DamageEvent` (`src/core/DamageEvent.h`) : montant, direction, force de
  recul, et le `Damage` qui l'a produit.
- Les listeners implémentent `IHealthListener` et s'abonnent avec
  `Subscribe` / `Unsubscribe` (même schéma que `ICollisionListener`, voir
  [physique.md](physique.md)).
- `SpawnOnDeathComponent.health_pack` permet aux ennemis de laisser un pack de
  soin ramassable. Sa chance augmente linéairement avec les PV manquants,
  jusqu'à 25 % à 0 PV ; le pack rend 25 % des PV maximum.

Les objets ramassables (orbes d'XP, packs de soin, améliorations) portent un
`AttractToSensedTargetComponent` (`transform`, `sensor`, `acceleration`,
`max_speed`) : ils accélèrent vers la cible la plus proche de leur
`TargetSensorComponent`, le joueur. Le ramassage se fait au contact :
`ExperiencePickupComponent`, `HealthPackPickupComponent` et
`UpgradeDropPickupComponent` (`collider`), qui demande une offre de skills au
`SkillChoiceComponent` du joueur (voir [skills.md](skills.md)).

Components qui réagissent à la santé (champ `health`) :

| Component                       | Effet                                                   |
| ------------------------------- | ------------------------------------------------------- |
| `KnockbackComponent`            | recul selon la direction et la force du coup (`resistance`) |
| `HitFlashComponent`             | teinte le sprite (`color`) pendant `duration`           |
| `CameraKickOnDamagedComponent`  | secousse de caméra (`shake`), sauf dégâts sur la durée si `ignore_damage_over_time` |
| `DestroyOnDeathComponent`       | détruit l'entité à la mort                              |
| `LoadSceneOnDeathComponent`     | charge `scene` à la mort (game over du joueur)          |
| `RecordLevelOnDeathComponent`   | retient le niveau atteint pour l'écran de fin           |
| `PlayerHealthPublisherComponent`| publie la vie du joueur en data sources (HUD)           |
| `SpawnParticlesOnDamagedComponent` | lance `effect` (particle asset) à la position de `transform` à chaque coup |
| `PlaySoundOnHealthComponent`    | joue `damaged_sound` / `death_sound` (voir [audio.md](audio.md)) |

## Dégâts (`Damage`)

`Damage` (`src/abilities/Damage.h`) est un type polymorphe : en YAML, un champ
`damage` est un mapping avec `type` et les champs du type (voir
[format-yaml.md](format-yaml.md)). `Apply(health, direction)` applique le
coup et renvoie `false` s'il a été ignoré.

| Type              | Champs                                                    | Effet |
| ----------------- | --------------------------------------------------------- | ----- |
| `DirectDamage`    | `amount`, `knockback`                                     | coup simple |
| `BurnDamage`      | + `tick_ratio`, `duration`, `tick_interval`, `particles`   | coup, puis brûlure (`BurnComponent`) |
| `BleedDamage`     | idem                                                      | coup, puis saignement (`BleedComponent`) |
| `FrostDamage`     | `amount`, `knockback`, `duration`, `speed_multiplier`, `tint` | coup, puis ralentit et teinte la cible (`FrostComponent`) |
| `LightningDamage` | `amount`, `knockback`, `bounces`, `bounce_radius`, `target_channels`, `particles`, `arc`, `arc_spacing`, `arc_jitter` | coup, puis rebondit sur au plus `bounces` cibles proches |

```yaml
damage:
  type: BurnDamage
  amount: 40
  knockback: 1600
  particles: assets/particles/fire.particle.yaml
```

- **Dégâts sur la durée** (`DamageOverTime`, base de `BurnDamage` et
  `BleedDamage`) : après le coup, ajoute à la cible le component d'effet s'il
  n'existe pas (`DamageOverTimeComponent`), sinon le relance. Toutes les
  `tick_interval` (0,25 s), il inflige `amount × tick_ratio` (0,25) pendant
  `duration` (2 s), puis se retire tout seul. Brûlure et saignement sont deux
  components différents : ils se cumulent entre eux, pas avec eux-mêmes.
- **Gel** : `FrostComponent` ajoute un modificateur `speed` à la
  `StatsComponent` de la cible (voir plus bas) ; sans elle, pas de
  ralentissement.
- `Heal` / `DirectHeal` (`amount`) : même principe pour le soin, utilisé par
  `ContactHealComponent`.

Ajouter un type de dégâts : une classe dérivée de `Damage` (ou de
`DamageOverTime`) dans `src/abilities/`, enregistrée par
`REGISTER_POLYMORPHIC(Damage, NomDuType)` dans son `.cpp`.

## Sources de dégâts

| Component                    | Dégâts infligés                                          |
| ---------------------------- | -------------------------------------------------------- |
| `ContactDamageComponent`     | au contact du collider (`target_channel`), toutes les `interval` |
| `DamageAuraComponent`        | aux cibles dans `radius`, toutes les `interval` ; alterne actif / inactif si `active_duration` et `inactive_duration` sont donnés ; `visual` (`AuraVisualComponent`) suit son rayon et n'est visible que si l'aura est active |
| `ProjectileComponent`        | à l'impact (`target_channels`, `pierce` cibles traversées) ; `spawn_on_end` spawn une entité là où il finit (impact ou fin de `distance`) |
| `ExplodeAfterDelayComponent` | dans `radius` après `delay` (bombes)                     |
| attaques (`AttackComponent`) | voir plus bas                                            |

Les projectiles utilisent `ParticleEmitterComponent` pour leur traînée, orientée
à l'opposé du déplacement. Chaque asset choisit son effet élémentaire.

`SlowProjectileInAuraComponent` (`projectile`, `aura`, `speed_multiplier`)
ralentit un projectile tant que sa `DamageAuraComponent` est active et touche
une cible : la boule reste plus longtemps sur la cible pour infliger plus de
dégâts.

Les canaux de collision (`target_channels`…) sont décrits dans
[physique.md](physique.md).

## Attaques

`AttackComponent` (`src/components/AttackComponent.h`) est la base des
attaques d'arme. Champs communs : `auto_trigger` (`true` par défaut :
l'attaque se lance seule dès que le cooldown et la cible le permettent) et
`visual` (sprite affiché pendant l'attaque). Une attaque trouve sa cible avec
un `TargetSensorComponent` (`radius`, `target_channels`).

| Component                   | Attaque                                                 |
| --------------------------- | ------------------------------------------------------- |
| `SlashComponent`            | coup circulaire autour du porteur, combo avec coup final (`finisher_damage`, `combo_length`) |
| `ThrustAttackComponent`     | estocade en ligne (`distance`, `width`, `charges`)      |
| `SpinAttackComponent`       | tourbillon de `turns` tours pendant `duration`          |
| `ProjectileAttackComponent` | spawn `projectile` (entity asset) vers la cible         |
| `PulseAttackComponent`      | frappe toutes les cibles du capteur (`damage`) toutes les `interval` |

Autour des attaques :

- `SlashTrailComponent` (`slash`, `color`, `inner_radius`, `outer_radius`,
  `length`, `retract_duration`, `texel_size`) dessine la traînée en arc d'un
  `SlashComponent`.
- `LaunchSlashWaveOnAttackComponent` (`attack`, `transform`, `wave`) lance
  l'entité `wave` au début de chaque attaque. Cette entité porte un
  `SlashWaveComponent` (`damage`, `target_channels`, `speed`, `distance`,
  `radius`) : une vague qui avance en ligne droite et blesse une fois chaque
  cible touchée, dessinée par `SlashWaveTrailComponent`. Les angel knights
  s'en servent.
- `PlaySoundOnAttackComponent` (`attack`, `sound`) joue un son au début de
  chaque attaque (voir [audio.md](audio.md#sons-de-combat)).

Les armes (`assets/entities/sword.entity.yaml`…) sont des entités attachées au
joueur par `SkillChoiceComponent` (voir [skills.md](skills.md)) : un
`OrbitComponent` les fait tourner autour de lui.

`TriggerAttackOnPresenceComponent` (`attack`, `sensor`, `presence_time`)
lance une attaque en `auto_trigger: false` quand son capteur voit une cible
depuis `presence_time` sans interruption : le boss frappe le joueur qui reste
trop longtemps près de lui. Le compteur repart de zéro dès que le capteur est
vide ou que l'attaque part.

## Stats

Les stats modifient des valeurs de base sans toucher aux components qui les
utilisent. Stats existantes (`src/core/Stat.h`) : `damage`, `speed`,
`max_health`, `range`, `aura_range`, `spawn_interval`, `cooldown`.

- `StatsComponent` (sur le joueur) stocke des modificateurs, au plus
  `MaxModifiers` (32). `Apply(stat, base)` renvoie
  `(base + somme des add) × produit des multiply`, jamais négatif.
- `StatModifierComponent` (`stat`, `add`, `multiply`) ajoute un modificateur à
  la première `StatsComponent` trouvée en remontant les `Transform` parents,
  et le retire à son `CleanUp`. C'est le contenu habituel d'un skill passif :

```yaml
components:
  Transform: {}
  StatModifierComponent: {stat: cooldown, multiply: 0.9}
```

- Les components « stat » appliquent une stat à un autre component de leur
  entité. Ils retiennent la valeur de base au premier passage, puis la
  recalculent quand les modificateurs changent (`StatsWatcher`, révision de
  la `StatsComponent`) :

| Component                | Stat         | Applique à                                   |
| ------------------------ | ------------ | -------------------------------------------- |
| `DamageStatComponent`    | `damage`     | dégâts de `slash` (et coup final), `contact` (`ContactDamageComponent`), `aura` (`DamageAuraComponent`) ; au moins un |
| `CooldownStatComponent`  | `cooldown`   | cooldown de `attack`                         |
| `RangeStatComponent`     | `range`      | rayon de `sensor`, et `trail` / `thrust`     |
| `SpeedStatComponent`     | `speed`      | vitesse de `movement`                        |
| `MaxHealthStatComponent` | `max_health` | vie maximum de `health`, en gardant le ratio de vie |

  `aura_range`, `spawn_interval` et une partie de `damage` sont lues
  directement par `DamageAuraComponent`, `SpawnPeriodicallyComponent`,
  `ProjectileAttackComponent` et `ShootWhileStoppedComponent` (dégâts des
  projectiles au tir).

Les ennemis ont aussi leurs stats : `enemy_base` porte une `StatsComponent`
avec `SpeedStatComponent` et `MaxHealthStatComponent`, et les ennemis qui
infligent des dégâts un `DamageStatComponent` (`contact`, `aura`). Le gel
(`FrostComponent`) les ralentit donc aussi. Les dégâts d'une entité spawnée
plus tard par un projectile (explosion de `spawn_on_end`) ne suivent pas les
stats du tireur.

### Scaling selon le niveau du joueur

`ScaleWithPlayerLevelComponent` (dans `enemy_base`) lit `player.level` quand
l'ennemi apparaît et ajoute à sa `StatsComponent` des multiplicateurs de
`1 + par_niveau × (niveau - 1)` :

| Champ                  | Stat         | Valeur de `enemy_base` |
| ---------------------- | ------------ | ---------------------- |
| `health_per_level`     | `max_health` | 0.12                   |
| `damage_per_level`     | `damage`     | 0.08                   |
| `speed_per_level`      | `speed`      | 0.02                   |
| `max_speed_multiplier` | plafond du multiplicateur de vitesse (>= 1) | 1.4 |
| `follow_level`         | recalcule à chaque changement de niveau | non  |

Sans `follow_level`, le niveau est lu une seule fois : un ennemi déjà en jeu
ne change pas quand le joueur monte de niveau. Le knight porte aussi ce
component, avec `follow_level: true`, `health_per_level: 0.08` et
`damage_per_level: 0.1` : ses dégâts et sa vie max suivent la force des
ennemis, et comme le ratio de vie est gardé, monter de niveau soigne un peu. Les modificateurs sont retirés au `CleanUp`, un
ennemi remis dans un pool repart donc de ses valeurs de base.

Ajouter une stat : une valeur dans `Stat` et `StatNames`, puis un component
(ou un component existant) qui appelle `StatsComponent::Apply`.
