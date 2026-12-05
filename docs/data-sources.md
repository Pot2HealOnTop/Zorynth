# Data sources

Les data sources (`src/data/`) permettent au World (components) et à l'UI de
s'échanger des valeurs sans se connaître : un côté publie une source sous un
nom, l'autre la retrouve par ce nom et s'y abonne.

## Briques

- `DataSourceBase` : partie non template. Gère les listeners abonnés (au plus
  `MaxListeners`), `Notify()` (protégé) et l'identité du type de valeur.
- `IDataSourceListener` : à implémenter pour être prévenu,
  `OnDataSourceChanged(const DataSourceBase &source)`.
- `DataSource<T>` : ce que voient les lecteurs. `GetValue()` + abonnement, pas
  de setter.
- `ValueDataSource<T>` : source simple modifiable. `Set(value)` ne notifie que
  si la valeur change (comparaison `==`).
- `DataSourceKey<T>` : clé typée d'une source, construite à la compilation à
  partir de son nom (hash FNV-1a 64 bits, comme `AssetKey`). Le registre
  compare des entiers ; le nom ne sert qu'aux messages d'erreur.
- `DataSourceRegistry` : sources par clé (au plus `MaxSources`). Possédé par
  `Game`, accessible via `context.DataSources`.

## Utilisation

La clé se déclare une fois, partagée par le producteur et les lecteurs :

```cpp
constexpr DataSourceKey<int> PlayerHealth{"player.health"};
```

Côté producteur, la source est un membre et s'enregistre :

```cpp
ValueDataSource<int> m_health{};

context.DataSources.Register(PlayerHealth, m_health);
m_health.Set(currentHealth);
```

Côté lecteur, on cherche la source puis on s'abonne :

```cpp
DataSource<int> *health = context.DataSources.Find(PlayerHealth);
if (health != nullptr) {
  health->Subscribe(*this);
}
```

`Find` renvoie `nullptr` si la clé est inconnue et appelle `Fatal` si la
source existe avec un autre type de valeur. Enregistrer deux sources sous la
même clé (même nom, ou collision de hash) appelle `Fatal`.

## Durée de vie

- Une source détruite se retire d'elle-même du registre.
- Une source détruite alors que des listeners y sont encore abonnés : `Fatal`.
- Un listener détruit alors qu'il est encore abonné : `Fatal`. Le lecteur se
  désabonne donc dans son `CleanUp`, et ne garde le pointeur obtenu par `Find`
  que tant qu'il est abonné.
- Un registre détruit avant ses sources les détache simplement.

## Évolutions prévues

`ValueDataSource` sert à la donnée atomique. D'autres implémentations de
`DataSource<T>` pourront venir plus tard sans changer les lecteurs : sources
filtrées (une fonction et des sources paramètres auxquelles elles s'abonnent,
recalculées quand un paramètre change ; une source peut donc être elle-même
`IDataSourceListener`), listes de sources, agrégats.
