# Input

`InputManager` (`src/core/InputManager.h`) est possédé par `Game` et mis à
jour une fois par frame, avant la scène. Il contient une seule action map,
`action::Default`, accessible via `context.Input.GetActionMap()`.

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
- `ActionMap` : groupe d'actions activable / désactivable (`Enable`,
  `Disable`).

## Actions existantes (`action::Default`)

| Action               | Type                   | Touches                |
| -------------------- | ---------------------- | ---------------------- |
| `Movement`           | `Action<sf::Vector2f>` | `W` `A` `S` `D` (ZQSD en AZERTY), flèches |
| `ToggleDebugPhysics` | `Action<bool>`         | `F1`                   |
| `DebugSwapPalette`   | `Action<bool>`         | `F2`                   |

Les bindings utilisent des scancodes (`sf::Keyboard::Scan`) : la position
physique de la touche, indépendante de la disposition du clavier.

## Utilisation dans un component

```cpp
const sf::Vector2f direction = context.Input.GetActionMap().Movement.GetValue();
```

Ajouter une action : déclarer le membre dans `action::Default`
(`src/input/DefaultCharacterActionMap.h`), le binder dans le constructeur et
l'ajouter à `Default::Update`.
