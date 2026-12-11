# Input

`InputManager` (`src/core/InputManager.h`) est possédé par `Game` et mis à
jour une fois par frame, avant la scène. Il contient les action maps
`action::Default` (le jeu, `context.Input.GetActionMap()`), `action::UI`
(l'interface, `context.Input.GetUIActionMap()`) et, en debug seulement,
`action::Debug` (`context.Input.GetDebugActionMap()`). La map UI est mise à
jour en premier.

## Briques (`src/input/`)

- `Input` : une source physique (`KeyInput` par scancode, `MouseInput` par
  bouton), créée avec les helpers `Key(...)` et `Mouse(...)`.
- `Action<T>` : une action de jeu liée à une ou plusieurs entrées.
  - `Action<bool>` : bouton ; `GetValue()`, `IsPressedThisFrame()`,
    `IsReleasedThisFrame()`.
  - `Action<float>` : axe, bindé par paires négatif / positif, valeur dans
    [-1, 1].
  - `Action<sf::Vector2f>` : direction 2D bindée par haut / bas / gauche /
    droite, normalisée.
  - Sans focus de la fenêtre, une action reste inactive sauf si
    `WorkUnfocused` est vrai.
  - `BlockableByUI` : voir [Consommation par l'UI](#consommation-par-lui).
- `PointerAction` : position de la souris en pixels dans la fenêtre
  (`GetValue()`), lue par l'action elle-même ; `HasMovedThisFrame()`. Hors
  focus ou map désactivée, la position ne bouge plus.
- `ActionMap` : groupe d'actions activable / désactivable (`Enable`,
  `Disable`). `IsBoundTo(input)` dit si une de ses actions utilise cette
  entrée (`Input::IsSameAs` : même touche ou même bouton).

## Actions existantes (`action::Default`)

| Action               | Type                   | Touches                |
| -------------------- | ---------------------- | ---------------------- |
| `Movement`           | `Action<sf::Vector2f>` | `W` `A` `S` `D` (ZQSD en AZERTY), flèches |

`Movement` est bloquable par l'UI.

## Actions de debug (`action::Debug`)

| Action               | Type           | Touche | Effet                                  |
| -------------------- | -------------- | ------ | -------------------------------------- |
| `ToggleDebugPhysics` | `Action<bool>` | `F1`   | affichage debug de la physique         |
| `SwapPalette`        | `Action<bool>` | `F2`   | ligne de palette suivante (`DebugPaletteSwapComponent`) |
| `ToggleUIDemo`       | `Action<bool>` | `F3`   | écran de démo de l'UI                  |
| `ToggleInvincible`   | `Action<bool>` | `F5`   | triche : joueur invincible (`DebugCheatComponent`) |
| `ToggleOneShot`      | `Action<bool>` | `F6`   | triche : dégâts du joueur ×1000 (`DebugCheatComponent`) |
| `LevelUp`            | `Action<bool>` | `F7`   | triche : passe au niveau suivant (`DebugCheatComponent`) |
| `FullHeal`           | `Action<bool>` | `F8`   | triche : soin complet (`DebugCheatComponent`) |
| `SkipToBoss`         | `Action<bool>` | `F9`   | triche : détruit la vague en cours et lance la dernière, le boss (`DebugSkipWavesComponent`) |

Cette map n'existe qu'avec le define `ZORYNTH_DEBUG`, ajouté par `make debug`
(`src/input/DebugActionMap.h`, `src/core/InputManager.h`). Tout code qui la lit
doit être entre `#ifdef ZORYNTH_DEBUG` et `#endif` : en release, ni la map ni
ses touches n'existent. Elle n'est jamais bloquée par l'UI.

## Actions de l'UI (`action::UI`)

| Action            | Type                   | Entrées                                   |
| ----------------- | ---------------------- | ----------------------------------------- |
| `Navigate`        | `Action<sf::Vector2f>` | `W` `A` `S` `D`, flèches                  |
| `Submit`          | `Action<bool>`         | `Entrée`, `Espace`                        |
| `Cancel`          | `Action<bool>`         | `Échap`                                   |
| `Click`           | `Action<bool>`         | bouton gauche de la souris                |
| `Pointer`         | `PointerAction`        | position de la souris                     |
| `Wheel`           | `WheelAction`          | molette verticale de la souris            |
| `HorizontalWheel` | `WheelAction`          | molette horizontale, ou verticale + Shift |

`Wheel.GetValue()` est la rotation de la molette pendant la frame (positive
vers le haut, 0 sans rotation). Une rotation de la molette verticale avec Shift
enfoncé compte pour `HorizontalWheel`, pas pour `Wheel`. La molette n'existe qu'en événement SFML :
`InputManager::HandleEvent` la transmet à la map, qui la publie au `Update`.

Désactivée par défaut. `UIRoot` l'active à chaque frame tant que l'écran du
sommet contient un élément focusable visible, et la désactive sinon (voir
[Focus et navigation](ui.md#focus-et-navigation)). L'activation prend effet à
la frame suivante, la map étant mise à jour avant l'UI.

## Consommation par l'UI

Tant que la map UI est activée, une action de jeu marquée
`BlockableByUI = true` ignore toute entrée aussi liée à une action de la map
UI. Ses autres entrées marchent toujours. Les actions non bloquables ne sont
jamais affectées.

Exemple : UI activée, `Movement` ne réagit plus à `WASD` ni aux flèches (pris
par `Navigate`) ; les touches de debug marchent toujours.

Les bindings utilisent des scancodes (`sf::Keyboard::Scan`) : la position
physique de la touche, indépendante de la disposition du clavier.

## Utilisation dans un component

Le knight se déplace avec `PlayerApplyMoveComponent` (`movement`), qui passe
chaque frame l'action `Movement` à son `MovementComponent`. Un autre
component lit une action de la même façon :

```cpp
const sf::Vector2f direction = context.Input.GetActionMap().Movement.GetValue();
```

Ajouter une action : déclarer le membre dans `action::Default`
(`src/input/DefaultCharacterActionMap.h`), le binder dans le constructeur
(avec `BlockableByUI = true` si l'UI doit pouvoir la bloquer) et l'ajouter à
`Default::Update` et `Default::IsBoundTo`. Même chose pour `action::UI`
(`src/input/UIActionMap.h`).

## Saisie de texte (`TextInput`)

`TextInput` (`src/input/TextInput.h`) donne ce qui a été tapé pendant la
frame, pour les champs de texte de l'UI :

```cpp
const TextInput &text = context.Input.GetTextInput();
for (int index = 0; index < text.GetCharacterCount(); index++) {
  Insert(text.GetCharacter(index));
}
```

- `Game` passe chaque événement SFML à `InputManager::HandleEvent`, qui le
  transmet à `TextInput` ; `InputManager::Update` publie ensuite ce qui a été
  reçu pour la frame (`TextInput::Update`), vidé à la frame suivante.
- Caractères : les `TextEntered` imprimables (code Unicode `char32_t`,
  disposition du clavier et répétition du système comprises), au plus
  `TextInput::MaxCharacters` (64) par frame. Les caractères de contrôle
  (retour arrière, entrée…) n'y sont pas.
- Touches d'édition : `TextEditKey` (`Left`, `Right`, `Home`, `End`,
  `Backspace`, `Delete`, `Enter`), lues sur les `KeyPressed`, donc répétées
  quand la touche reste enfoncée, au plus `TextInput::MaxEditKeys` (64) par
  frame.
- `TextInput` ne bloque aucune action : c'est au champ de texte focalisé de
  décider ce qu'il consomme.
