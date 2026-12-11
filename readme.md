# Zorynth

Jeu en C++ inspiré de *Vampire Survivors*, réalisé dans le cadre d'un projet
d'évaluation à l'école.

## Prérequis

- Un compilateur C++20 (`g++` par défaut, modifiable via `CXX`) et GNU `make`.
- [SFML](https://www.sfml-dev.org/) 3.1, modules `graphics`, `window`,
  `system` et `audio`.
- libyaml et `pkg-config` (paquet `yaml-0.1`). Si la bibliothèque est absente,
  `tools/CheckLibyaml.sh` indique la commande d'installation (pacman, apt, dnf
  ou brew) et propose de la lancer.
- [Git LFS](https://git-lfs.com/) : les sons et musiques (`*.wav`, `*.mp3`,
  `*.ogg`) sont stockés en LFS. Lancer `git lfs install` une fois avant de
  cloner (ou `git lfs pull` après coup), sinon ces fichiers ne sont que des
  pointeurs texte.

## Compilation et lancement

Toutes les commandes se lancent depuis la racine du dépôt.

| Commande         | Effet                                                         |
| ---------------- | ------------------------------------------------------------- |
| `make`           | build release (`-O2`) dans `bin/zorynth`                      |
| `make debug`     | build debug (ASan / UBSan) dans `bin/zorynth-debug`           |
| `make editor`    | build debug de l'éditeur dans `bin/zorynth-editor`            |
| `make run`       | build release puis lancement                                  |
| `make run-debug` | build debug puis lancement                                    |
| `make run-editor` | build de l'éditeur puis lancement                             |
| `make clean`     | supprime `obj/`, `bin/` et `src/generated/`                   |
| `make re`        | `clean` puis `make`                                           |
| `make info`      | affiche le mode, la cible, les sources et les objets          |
| `make catalog`   | génère `src/generated/AssetCatalog.h` sans compiler le jeu    |

Le jeu charge ses assets par chemin relatif : il doit être lancé depuis la
racine (`./bin/zorynth`).

Chaque build valide les assets : après l'édition de liens, `make` exécute
`./bin/zorynth --validate`, qui charge tous les assets du catalogue et
instancie chaque entité et chaque scène. Le build échoue si un asset est
invalide. La commande peut aussi être lancée à la main.

## Contrôles

| Touche                    | Action                                          |
| ------------------------- | ----------------------------------------------- |
| `W` `A` `S` `D` / flèches | déplacement, navigation dans les menus          |
| `Entrée` / `Espace`       | valider dans un menu                            |
| `Échap`                   | annuler / fermer un menu                        |
| clic gauche               | cliquer sur un bouton                           |

En build debug seulement :

| Touche | Action                                          |
| ------ | ----------------------------------------------- |
| `F1`   | affiche / masque le debug de la physique        |
| `F2`   | change la palette des sprites concernés         |
| `F3`   | affiche / masque l'écran de démo de l'UI        |
| `F5`   | triche : joueur invincible (bascule)            |
| `F6`   | triche : tue les ennemis en un coup (bascule)   |
| `F7`   | triche : passe au niveau suivant                |
| `F8`   | triche : soin complet                           |
| `F9`   | triche : passe les vagues et lance le boss      |

Les touches sont des scancodes (position physique) : `W` `A` `S` `D`
correspondent à `Z` `Q` `S` `D` sur un clavier AZERTY. Les bindings sont
définis dans `src/input/` (`DefaultCharacterActionMap.h`, `UIActionMap.h`,
`DebugActionMap.h`).

## Organisation du dépôt

```
src/              code du jeu
├── core/         boucle de jeu, Entity, Component, World, Scene, managers
├── components/   un XxxComponent par responsabilité
├── abilities/    effets appliqués aux entités (dégâts, soin)
├── spawning/     stratégies de spawn des vagues
├── shooting/     motifs de tir des ennemis
├── assets/       types d'assets, AssetManager, validation
├── data/         data sources (valeurs partagées World / UI)
├── filters/      filtres de data sources
├── commands/     commandes lancées par l'UI et les components
├── ui/           éléments d'UI, UIRoot
├── input/        actions et bindings clavier / souris
├── physics/      collisions, requêtes, grille spatiale
├── audio/        sound manager et music manager
├── yaml/         lecture des fichiers YAML (libyaml)
├── debug/        outils de debug, compilés seulement en debug
├── editor/       éditeur, compilé seulement par `make editor`
├── generated/    catalogue d'assets généré au build (ignoré par git)
└── main.cpp
tools/            générateur du catalogue, vérification de libyaml
assets/           assets du jeu (textures, shaders, sons, musiques, YAML)
art/              fichiers sources des graphismes
obj/              objets et outils compilés (généré, ignoré par git)
bin/              exécutables (généré, ignoré par git)
```

## Architecture

- `Game` possède la fenêtre, l'`InputManager`, l'`AssetManager`, le
  `SoundManager`, le `MusicManager` et la `Scene`, et fait tourner la boucle
  principale.
- La `Scene` contient un `World`, qui possède les `Entity` et les managers
  (rendu, physique, caméras). Les spawns et destructions sont différés et
  appliqués à chaque frame.
- Une `Entity` n'a pas de comportement propre : elle porte des `Component`
  (`Initialize` / `Update` / `CleanUp`). Entités et components sont référencés
  par des `Handle<T>`.
- Les entités et les scènes sont décrites en YAML : *entity assets*
  (`.entity.yaml`, liste de components et de leurs champs), *scene assets*
  (`.scene.yaml`, entités à instancier et hiérarchie), *UI assets*
  (`.ui.yaml`) et *data assets* (`.animation.yaml`, `.skill.yaml`,
  `.wave.yaml`, `.particle.yaml`…). Chaque component s'enregistre par son nom
  dans son `.cpp`.
- L'UI (`UIRoot`, pile d'écrans) est séparée du `World` ; les deux
  communiquent par des *data sources* et des commandes.
- Au build, `tools/AssetCatalogGenerator.cpp` parcourt les assets et génère
  `src/generated/AssetCatalog.h`, qui expose une clé typée par asset
  (`catalog::...`).

La documentation détaillée des systèmes se trouve dans
[`docs/`](docs/README.md).

## Conventions

- Pas d'allocation dynamique pour les collections : buffers de taille fixe
  avec une constante `MaxXxx`.
- Pas de `<algorithm>`, `std::ranges`, lambdas utilitaires ni d'itérateurs :
  boucles indexées explicites.
- Pas de commentaires : noms explicites et fonctions nommées.
- Types SFML plutôt que la bibliothèque standard quand ils existent
  (`sf::Time`, `sf::Angle`, `sf::Vector2f`, `sf::FloatRect`…).
- `std::unique_ptr` pour la possession, jamais de `new` / `delete`.
- Formatage clang-format, style LLVM.
- Texte affiché au joueur en ASCII uniquement : la police du jeu n'a ni
  accents ni caractères peu communs (voir [`docs/skills.md`](docs/skills.md)).
  L'éditeur (Roboto) les accepte.
- Le build doit passer sans warning (`-Wextra -Wpedantic -Wshadow
  -Wconversion`, `-Wfatal-errors`).

## Workflow

- Une issue GitLab par tâche, une branche `<iid>-<titre>` et une merge request
  vers `main` ; aucun commit direct sur `main`.
- Merge en rebase : la branche doit être à jour avec `main`.
- Commits courts et atomiques, au format `[type] message` avec
  `type` ∈ `feat`, `fix`, `refactor`, `chore`, en français à la 3e personne
  (`[feat] ajoute la mort au health component`).

## Crédits

Polices : Alagard (Hewett Tsoi) et Roboto (Christian Robertson, Apache 2.0),
voir `assets/fonts/`.

Bibliothèques : [SFML](https://www.sfml-dev.org/) (zlib/png) et
[libyaml](https://pyyaml.org/wiki/LibYAML) (MIT).
