# Audio

Sons et musiques passent par deux managers possédés par `Game` : ils
survivent aux changements de scène et sont exposés dans `GameContext`. Les
fichiers sont des assets (voir [assets.md](assets.md#sons-et-musiques)).

## SoundManager

`SoundManager` (`src/audio/SoundManager.h`, `context.Sounds`) joue les effets
courts :

```cpp
context.Sounds.Play(m_sound);
```

- `MaxVoices` (32) voix fixes ; une voix libérée quand son son est fini
  (`Update`, appelé par `Game` à chaque frame).
- Pas de saturation : un même son n'est pas lancé s'il joue déjà
  `max_instances` fois (3 par défaut) ou s'il a été lancé il y a moins de
  `min_interval` (50 ms). 30 orbes ramassées d'un coup ne font donc pas 30
  sons.
- Volume des sons : 70 par défaut (`SetVolume`, de 0 à 100).

`Play` renvoie `false` si le son a été ignoré (invalide, trop d'instances,
trop tôt, plus de voix libre).

## MusicManager

`MusicManager` (`src/audio/MusicManager.h`, `context.Music`) lit une musique
en boucle, en streaming depuis le fichier du `MusicAsset` :

```cpp
context.Music.CrossFadeTo(m_music, sf::seconds(1.5f));
```

- Deux pistes : la nouvelle musique monte de 0 au volume pendant le fondu,
  l'ancienne descend puis s'arrête. Un fondu de 0 change d'un coup.
- Demander la musique déjà en cours ne fait rien : chaque scène peut donc
  demander sa musique sans la relancer.
- Le fondu suit le temps réel (son propre `sf::Clock`), pas le temps du jeu :
  il continue pendant une pause.
- Volume de la musique : 50 par défaut (`SetVolume`, de 0 à 100). `Stop()`
  coupe tout.

## Musique du jeu

- Chaque scène du jeu déclare `music: assets/music/game_music.mp3` : le menu,
  la partie, le game over et la victoire. `Scene::Initialize` y passe en fondu
  de 1,5 s ; comme la musique est la même, passer du menu à la partie ne la
  relance pas.
- `PlayMusicComponent` (`music`, `fade`) passe en fondu à sa musique à son
  `Initialize`. La god mother en porte un avec `boss_music` : la musique
  change dès son apparition. Sa mort lance la victoire, celle du joueur le
  game over : ces scènes repassent en fondu à `game_music`.

## Sons de combat

Seules les attaques du joueur et du boss font du bruit : les tirs des ennemis
restent muets pour ne pas saturer.

- `AttackComponent` compte les attaques lancées (`GetStartedCount`) : une
  attaque appelle `NotifyStarted()` quand elle part.
- `PlaySoundOnAttackComponent` (`attack`, `sound`) joue son son à chaque
  nouvelle attaque de `attack`.
- `ExplodeAfterDelayComponent` accepte un `sound` optionnel, joué à
  l'explosion.

| Attaque                                                   | Son               |
| --------------------------------------------------------- | ----------------- |
| épées, katana, espadons, sabre, slashes de la god mother, angel knights | `sword_slash.wav` |
| rapières de foudre (ultime, angel knight), boule électrique | `electric.wav`  |
| boules de feu et de givre                                 | `fire_ball.wav`   |
| bombe                                                     | `explosion.wav`   |

## Sons de vie et de progression

Les listeners (`IHealthListener`, `IExperienceListener`, collisions) ne
reçoivent pas le contexte : ces components gardent le `SoundManager` du
contexte reçu à leur `Initialize`.

- `PlaySoundOnHealthComponent` (`health`, `damaged_sound`, `death_sound`,
  au moins un des deux) : le knight joue `player_hit.wav` quand il est
  touché ; `enemy_base` et les angel knights jouent `death_enemy_sound.wav`
  à leur mort.
- `PlaySoundOnLevelUpComponent` (`experience`, `sound`) : `level_up.wav` sur
  le knight.
- `sound` optionnel de `ExperiencePickupComponent` (`xp_pickup.wav`) et de
  `HealthPackPickupComponent` (`heal_sound.wav`), joué au ramassage.
- `choose_sound` optionnel de `SkillChoiceComponent` (`weapon_equip.wav`),
  joué quand le joueur choisit une amélioration.
