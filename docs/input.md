# Input

`InputManager` (`src/core/InputManager.h`) est possédé par `Game` et mis à
jour une fois par frame, avant la scène. Il contient deux action maps :
`action::Default` (le jeu, `context.Input.GetActionMap()`) et `action::UI`
(l'interface, `context.Input.GetUIActionMap()`). La map UI est mise à jour en
premier.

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
| `ToggleDebugPhysics` | `Action<bool>`         | `F1`                   |
| `DebugSwapPalette`   | `Action<bool>`         | `F2`                   |
| `ToggleUIDemo`       | `Action<bool>`         | `F3`                   |

Seul `Movement` est bloquable par l'UI.

## Actions de l'UI (`action::UI`)

| Action     | Type                   | Entrées                                   |
| ---------- | ---------------------- | ----------------------------------------- |
| `Navigate` | `Action<sf::Vector2f>` | `W` `A` `S` `D`, flèches                  |
| `Submit`   | `Action<bool>`         | `Entrée`, `Espace`                        |
| `Cancel`   | `Action<bool>`         | `Échap`                                   |
| `Click`    | `Action<bool>`         | bouton gauche de la souris                |
| `Pointer`  | `PointerAction`        | position de la souris                     |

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
par `Navigate`) ; `F1`, `F2` et `F3` marchent toujours.

Les bindings utilisent des scancodes (`sf::Keyboard::Scan`) : la position
physique de la touche, indépendante de la disposition du clavier.

## Utilisation dans un component

```cpp
const sf::Vector2f direction = context.Input.GetActionMap().Movement.GetValue();
```

Ajouter une action : déclarer le membre dans `action::Default`
(`src/input/DefaultCharacterActionMap.h`), le binder dans le constructeur
(avec `BlockableByUI = true` si l'UI doit pouvoir la bloquer) et l'ajouter à
`Default::Update` et `Default::IsBoundTo`. Même chose pour `action::UI`
(`src/input/UIActionMap.h`).
