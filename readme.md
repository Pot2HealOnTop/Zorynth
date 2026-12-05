# Zorynth

> Jeu d'action / survie en vue du dessus dans un univers de fantasy, inspiré de *Vampire Survivors*.
> Projet d'école d'ingénieur — évaluation du **C++** et de la **programmation orientée objet**, réalisé avec **SFML 3.1**.

---

## Sommaire

- [Présentation](#présentation)
- [Gameplay](#gameplay)
- [Univers](#univers)
- [Prérequis](#prérequis)
- [Compilation et lancement](#compilation-et-lancement)
- [Contrôles](#contrôles)
- [Architecture du projet](#architecture-du-projet)
- [Concepts POO mis en œuvre](#concepts-poo-mis-en-œuvre)
- [Organisation des fichiers](#organisation-des-fichiers)
- [Feuille de route](#feuille-de-route)
- [Auteurs](#auteurs)
- [Crédits et licence](#crédits-et-licence)

---

## Présentation

**Zorynth** est un *bullet heaven* / *roguelite* : le joueur incarne un héros perdu dans les terres
maudites de Zorynth et doit survivre le plus longtemps possible face à des vagues de créatures de
plus en plus nombreuses. Les attaques se déclenchent **automatiquement** ; le joueur se concentre
sur le déplacement, l'esquive et le choix de ses améliorations.

L'objectif pédagogique est de concevoir une architecture orientée objet propre (héritage,
polymorphisme, encapsulation, gestion des ressources) autour d'une boucle de jeu temps réel.

## Gameplay

- **Survie** : tenir le plus longtemps possible (objectif : 15 à 20 minutes par partie).
- **Attaques automatiques** : chaque arme a sa propre cadence, portée et trajectoire.
- **Vagues d'ennemis** : la difficulté augmente avec le temps (nombre, vitesse, nouveaux types, boss).
- **Expérience** : les ennemis vaincus lâchent des gemmes d'âme ; en monter de niveau permet de
  choisir une amélioration parmi trois propositions aléatoires.
- **Progression** : nouvelles armes, montée de niveau des armes existantes, bonus passifs
  (vitesse, points de vie, zone d'effet, régénération…).
- **Game over** : à la mort du héros, affichage du temps survécu, du niveau atteint et du nombre
  d'ennemis éliminés.

## Univers

Le royaume de Zorynth a été englouti par une brume arcanique qui ramène les morts à la vie et
corrompt la faune. Les derniers défenseurs du royaume partent affronter la horde.

| Catégorie | Exemples |
|-----------|----------|
| **Héros** | Chevalier (corps à corps, résistant), Mage (sorts à zone), Rôdeuse (projectiles rapides) |
| **Armes** | Épée tournoyante, boule de feu, flèches enchantées, aura sacrée, éclair en chaîne |
| **Ennemis** | Gobelins, squelettes, chauves-souris, slimes, orcs, spectres |
| **Boss** | Liche de la brume, dragon corrompu |

## Prérequis

| Outil | Version |
|-------|---------|
| Compilateur C++ | GCC ≥ 12 ou Clang ≥ 15 (support **C++17** minimum, requis par SFML 3) |
| SFML | **3.1** (modules `Graphics`, `Window`, `System`, `Audio`) |
| libyaml | **0.2** (détectée via `pkg-config yaml-0.1` ; si elle manque, `make` affiche la commande d'installation et propose de la lancer) |
| Build | `make` (ou CMake ≥ 3.24) |

### Installation de SFML

**Arch Linux**

```bash
sudo pacman -S sfml libyaml pkgconf base-devel
pacman -Qi sfml | grep Version   # vérifier que la version est bien 3.x
```

**Debian / Ubuntu** : la version des dépôts est souvent ancienne (2.x) ; il est conseillé de
compiler SFML 3.1 depuis les sources : <https://github.com/SFML/SFML>.

**Windows / macOS** : télécharger SFML 3.1 sur <https://www.sfml-dev.org/download/>.

## Compilation et lancement

```bash
git clone <url-du-depot> zorynth
cd zorynth
make            # compile : objets dans obj/, exécutable dans bin/
./bin/zorynth   # lance le jeu
```

`make` valide aussi tous les assets (`./bin/zorynth --validate`) dès que le
binaire ou un fichier de `assets/` ou `shader/` change : un YAML invalide fait
échouer le build avec `fichier:ligne:colonne` et la raison.

Autres cibles :

```bash
make clean      # supprime obj/ et bin/
make debug      # compile avec -g -O0 et les sanitizers
make catalog    # compile et lance le générateur de src/generated/AssetCatalog.h
```

> Le jeu doit être lancé depuis la racine du projet afin de trouver le dossier `assets/`.

## Contrôles

| Action | Touche |
|--------|--------|
| Se déplacer | `Z Q S D` / flèches directionnelles |
| Choisir une amélioration | `1` `2` `3` ou clic souris |
| Pause | `Échap` |
| Quitter | `Échap` puis *Quitter* |

## Architecture du projet

La boucle principale suit le schéma classique **événements → mise à jour → rendu**, avec un pas de
temps (`deltaTime`) mesuré par `sf::Clock` pour rendre le jeu indépendant du nombre d'images par seconde.

```
Game
 ├── StateManager ─── MenuState / PlayState / PauseState / LevelUpState / GameOverState
 ├── ResourceManager (textures, polices, sons — chargés une seule fois)
 └── PlayState
      ├── Player
      ├── EnemySpawner ──► std::vector<std::unique_ptr<Enemy>>
      ├── WeaponSystem ──► std::vector<std::unique_ptr<Weapon>>
      ├── std::vector<std::unique_ptr<Projectile>>
      ├── std::vector<ExperienceGem>
      ├── CollisionSystem
      └── HUD (barre de vie, barre d'XP, chronomètre)
```

Hiérarchie des entités :

```
Entity (abstraite : position, sprite, update(), draw())
 ├── Character (abstraite : points de vie, vitesse, takeDamage())
 │    ├── Player
 │    └── Enemy (abstraite)
 │         ├── Goblin
 │         ├── Skeleton
 │         ├── Bat
 │         └── Boss
 ├── Projectile
 └── ExperienceGem

Weapon (abstraite : cooldown, niveau, attack(), upgrade())
 ├── Sword
 ├── Fireball
 ├── MagicArrow
 └── HolyAura
```

## Concepts POO mis en œuvre

| Concept | Utilisation dans le projet |
|---------|----------------------------|
| **Encapsulation** | Attributs `private`/`protected`, accès via accesseurs ; l'état interne du joueur n'est modifiable que par ses méthodes |
| **Héritage** | Hiérarchies `Entity → Character → Enemy → Goblin…` et `Weapon → Fireball…` |
| **Polymorphisme** | Méthodes virtuelles `update()`, `draw()`, `attack()` appelées via des pointeurs sur la classe de base |
| **Classes abstraites** | `Entity`, `Enemy`, `Weapon`, `GameState` possèdent des méthodes virtuelles pures |
| **RAII & pointeurs intelligents** | `std::unique_ptr` pour la possession des entités, aucune allocation manuelle avec `new`/`delete` |
| **Surcharge d'opérateurs** | Opérations vectorielles via `sf::Vector2f`, comparaisons personnalisées si nécessaire |
| **Templates** | `ResourceManager<T>` générique pour les textures, polices et sons |
| **STL** | `std::vector`, `std::unordered_map`, `std::erase_if`, algorithmes `<algorithm>` |
| **Patrons de conception** | *State* (états du jeu), *Factory* (création des ennemis), *Observer* (événements de montée de niveau) |

## Organisation des fichiers

```
zorynth/
├── assets/
│   ├── fonts/
│   ├── sounds/
│   └── textures/
├── include/        # fichiers d'en-tête (.hpp)
├── src/            # fichiers sources (.cpp)
│   └── main.cpp
├── obj/            # fichiers objets (généré, ignoré par git)
├── bin/            # exécutable (généré, ignoré par git)
├── Makefile
└── readme.md
```

## Feuille de route

- [ ] Fenêtre SFML et boucle de jeu avec `deltaTime`
- [ ] Déplacement du joueur et caméra (`sf::View`) qui le suit
- [ ] Apparition des ennemis et poursuite du joueur
- [ ] Première arme automatique et collisions
- [ ] Gemmes d'expérience et montée de niveau
- [ ] Écran de choix d'amélioration
- [ ] Plusieurs armes et bonus passifs
- [ ] HUD (vie, XP, chronomètre, score)
- [ ] Menus (principal, pause, game over)
- [ ] Sons et musique
- [ ] Boss
- [ ] Sélection du héros
- [ ] Sauvegarde du meilleur score

## Auteurs

- *Nom Prénom* — rôle
- *Nom Prénom* — rôle

Projet réalisé dans le cadre du module de C++ / programmation orientée objet — *nom de l'école*, année 2026-2027.

## Crédits et licence

- Bibliothèque graphique : [SFML](https://www.sfml-dev.org/) (licence zlib/png).
- Inspiration : *Vampire Survivors* (poncle). Zorynth est un projet original à but pédagogique :
  aucun élément graphique ou sonore du jeu d'origine n'est réutilisé.
- Assets graphiques et sonores : *à compléter (auteur, source, licence de chaque pack utilisé)*.

Code source distribué à des fins pédagogiques — licence *à définir* (ex. MIT).
