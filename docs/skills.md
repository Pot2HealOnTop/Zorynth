# Skills

Les skills sont les améliorations proposées au joueur à chaque niveau : une
arme (`weapon`) ou un passif, rangé par type (`magic`, `stat`, `upgrade`). Un skill ne contient pas de
comportement : il désigne un entity asset, spawné quand le joueur le prend.

## Texte affiché au joueur : ASCII uniquement

**Interdit : lettres accentuées et caractères peu communs dans tout texte
affiché au joueur.** La police du jeu, `assets/fonts/alagard.ttf`, ne
contient que l'ASCII imprimable (de l'espace à `~`) et `¢ £ ¥ €` : un autre
caractère (`é`, `à`, `ç`, `œ`, `’`, `«`, `…`, espace insécable…) n'a pas de
glyphe et s'affiche mal ou pas du tout.

- Concerné : `name` et `description` des skills, et tout texte des écrans du
  jeu (`string` d'un `UIText`, valeurs des data sources affichées…).
- Écrire sans accent (`Epee`, `Une lame equilibree.`), avec une apostrophe
  droite `'` et des guillemets droits `"`.
- Pas concerné : l'éditeur, qui utilise Roboto (`roboto_regular.ttf`,
  `roboto_bold.ttf`), où les accents sont acceptés ; les commentaires YAML ;
  les valeurs `editor:` des sources (visibles seulement dans l'éditeur).

Pour vérifier les assets du jeu :

```sh
grep -rnP '[^\x00-\x7F]' assets --include='*.yaml' | grep -v '^assets/editor/'
```

## Skill (`*.skill.yaml`)

`Skill` (`src/assets/Skill.h`) est un data asset (`SkillAsset`) :

| Champ        | Type                | Rôle                                                       |
| ------------ | ------------------- | ---------------------------------------------------------- |
| `name`       | texte               | nom affiché sur la carte (ASCII)                           |
| `description`| texte               | description affichée sur la carte (ASCII)                  |
| `icon`       | texture             | image de l'icône                                           |
| `icon_area`  | `[x, y, w, h]`      | zone de la texture affichée                                |
| `kind`       | `weapon`, `magic`, `stat`, `upgrade` | type du skill (`magic` par défaut), voir ci-dessous |
| `entity`     | entity asset        | entité spawnée quand le skill est pris (obligatoire)       |
| `upgrade_of` | skill               | arme améliorée par ce skill (armes seulement)              |
| `requires`   | liste de `{skill}`  | skills à posséder avant d'être proposé (au plus 4)         |
| `max_stacks` | entier > 0          | nombre de fois qu'un passif peut être pris (1 par défaut)  |

```yaml
name: "Rapiere ultime"
description: "Deux estocades d'affilee."
icon: assets/textures/sword_base.png
icon_area: [32, 32, 16, 32]
kind: weapon
entity: assets/entities/ultimate_rapier.entity.yaml
upgrade_of: assets/skills/rapier.skill.yaml
```

Types (`kind`) :

| Type      | Skills                                                     |
| --------- | ---------------------------------------------------------- |
| `weapon`  | les armes, améliorations d'armes comprises                 |
| `magic`   | les passifs qui attaquent : boules, bombe, aura            |
| `stat`    | les bonus de stats : dégâts, portée, temps de recharge     |
| `upgrade` | les bonus d'un autre passif : aura étendue, mèche courte    |

Seul `weapon` change le comportement (une seule arme à la fois) ; les trois
autres sont des passifs. Le type sert surtout à varier les offres.

- **Arme** : le joueur n'en a qu'une. En prendre une autre détruit l'entité
  de l'arme actuelle et spawn la nouvelle.
- **Amélioration** (`upgrade_of`) : une arme qui remplace celle qu'elle
  améliore. Elle n'est proposée que si le joueur tient exactement cette
  arme ; une fois une arme améliorée en main, plus aucune arme de base n'est
  proposée. Seule une arme peut être une amélioration, et seulement d'une
  arme.
- **Passif** : chaque prise spawn une nouvelle entité, gardée jusqu'à la fin.
  En général un `StatModifierComponent` (voir [combat.md](combat.md)) ou un
  effet autonome (aura, boules en orbite…).

```yaml
# assets/entities/cooldown_buff.entity.yaml
components:
  Transform: {}
  StatModifierComponent: {stat: cooldown, multiply: 0.9}
```

- Un skill est possédé si c'est l'arme en main, une arme qu'elle améliore
  (directement ou non), ou un passif déjà pris. `requires` s'appuie sur
  cette règle.

## Skill pool (`*.skill_pool.yaml`)

`SkillPool` (`src/assets/SkillPool.h`) liste les skills qui peuvent être
proposés, avec un poids (entier > 0, 1 par défaut). Au plus
`SkillPool::MaxSkills` (32).

```yaml
skills:
  - {skill: assets/skills/sword.skill.yaml, weight: 10}
  - {skill: assets/skills/katana.skill.yaml, weight: 4}
```

Un skill absent du pool n'est jamais proposé, même s'il est éligible.

## SkillChoiceComponent

`SkillChoiceComponent` (`src/components/SkillChoiceComponent.h`), sur le
joueur, gère l'arme, les passifs et le tirage :

| Champ        | Rôle                                                            |
| ------------ | --------------------------------------------------------------- |
| `experience` | `ExperienceComponent` de la même entité, écouté pour les niveaux |
| `parent`     | `Transform` de la même entité, auquel les entités des skills sont attachées |
| `weapon`     | arme de départ (un skill `weapon`)                              |
| `pool`       | skill pool tiré à chaque niveau                                 |
| `on_offer`   | commandes globales lancées quand une offre est prête            |

```yaml
SkillChoiceComponent:
  experience: self
  parent: self
  weapon: assets/skills/sword.skill.yaml
  pool: assets/skill_pools/knight.skill_pool.yaml
  on_offer:
    - {command: pause_world}
    - {command: open_screen, params: [assets/screens/skill_choice.ui.yaml]}
```

Déroulement :

1. `ExperienceComponent` (`base_required_experience` puis
   `+ required_experience_growth` par niveau) appelle `OnLevelUp` à chaque
   niveau gagné : une offre est mise en attente. `RequestOffer()` en met une
   aussi, sans montée de niveau : `OfferSkillOnWaveClearedComponent`
   (champs `spawner`, `choice`) l'appelle à chaque vague vidée, sauf la
   dernière (place à l'écran de victoire).
2. Au prochain `Update` sans offre en cours, au plus `MaxOfferedSkills` (3)
   skills éligibles du pool sont tirés au hasard selon leur poids, sans
   doublon et de types différents : chaque carte est tirée parmi les skills
   d'un type pas encore proposé, et ne reprend un type déjà proposé que si
   plus aucun autre type n'est éligible, puis `on_offer` est lancé.
   Plusieurs niveaux d'un coup donnent plusieurs offres, l'une après l'autre.
   Rien d'éligible : pas d'offre.
3. L'écran écrit l'index choisi dans `skill_offer.chosen` ; au `Update`
   suivant le skill est pris (`Acquire`).

Éligible : posséder tous les `requires`, et pour une arme les règles
ci-dessus (pas l'arme en main), pour un passif être sous `max_stacks`.

## Drops d'amélioration

`UpgradeDropManagerComponent` sur le joueur compte les morts signalées par
`DropUpgradeOnDeathComponent` sur les ennemis. Un drop est tenté tous les
7 ennemis tués, avec une chance de 1/25 ; si aucun drop ne tombe, un est garanti
au 50e kill depuis le dernier drop. Il apparaît à la position de l'ennemi et
est attiré vers le joueur. Le ramasser déclenche l'offre habituelle de skills.

### Data sources de l'offre

Déclarées dans `src/data/SkillDataSourceKeys.h`, pour `N` de 0 à 2 :

| Source                     | Type      | Contenu                                  |
| -------------------------- | --------- | ---------------------------------------- |
| `skill_offer.N.name`       | `string`  | nom du skill proposé                     |
| `skill_offer.N.description`| `string`  | description                              |
| `skill_offer.N.icon`       | `texture` | icône                                    |
| `skill_offer.N.icon_area`  | `rect`    | zone de l'icône                          |
| `skill_offer.N.visible`    | `bool`    | `false` si l'emplacement est vide        |
| `skill_offer.chosen`       | `int`     | index choisi, écrit par l'UI (-1 sinon)  |

L'écran `assets/screens/skill_choice.ui.yaml` instancie trois
`assets/ui/skill_card.ui.yaml` et leur passe ces sources (`pass:`, voir
[assets.md](assets.md#éléments-en-yaml)). Chaque carte, au clic, écrit son
index (`set_int`), ferme l'écran et relance le monde (`resume_world`).

## Ajouter un skill

1. Créer l'entity asset de l'effet (`assets/entities/`), avec un `Transform`
   s'il doit suivre le joueur.
2. Créer `assets/skills/nom.skill.yaml` : texte en ASCII (voir plus haut),
   icône, `kind`, `entity`.
3. L'ajouter au pool `assets/skill_pools/knight.skill_pool.yaml` avec un
   poids.
4. `make` : la validation charge le skill et le pool.
