# Documentation de Zorynth

Guidelines sur le fonctionnement des systèmes du moteur. Ce n'est pas une
référence d'API : en cas de doute, le code dans `src/` fait foi.

| Fichier                                            | Sujet                                                        |
| -------------------------------------------------- | ------------------------------------------------------------ |
| [architecture.md](architecture.md)                 | Game / Scene / World, boucle de jeu, `GameContext`, erreurs  |
| [entites-et-components.md](entites-et-components.md) | `Entity`, `Component`, handles, cycle de vie, créer un component |
| [assets.md](assets.md)                             | catalogue généré, `AssetManager`, entity / scene / data assets, validation |
| [format-yaml.md](format-yaml.md)                   | `Describe`, types de champs, enums, références, types polymorphes |
| [physique.md](physique.md)                         | colliders, canaux, mobilité, événements, requêtes            |
| [rendu-et-camera.md](rendu-et-camera.md)           | `RenderManager`, renderables, sprites, palette swap, caméra, secousses, particules |
| [input.md](input.md)                               | `InputManager`, actions, action map                          |
| [ui.md](ui.md)                                     | éléments, conteneurs, `UIRoot`, pile d'écrans, commandes     |
| [data-sources.md](data-sources.md)                 | valeurs observables partagées entre World et UI, registre    |
| [editeur.md](editeur.md)                           | build éditeur, édition au niveau du YAML, éditeur d'UI       |
| [skills.md](skills.md)                             | skills, skill pools, offre au level up, texte ASCII du jeu   |
| [combat.md](combat.md)                             | santé, types de dégâts, attaques, stats et modificateurs     |
| [vagues-et-tirs.md](vagues-et-tirs.md)             | vagues, stratégies de spawn, entity pool, ennemis, motifs de tir |
| [audio.md](audio.md)                               | sound manager, music manager, sons du jeu                    |
