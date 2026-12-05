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
- `DataSourceRegistry` : sources par nom (au plus `MaxSources`, noms de
  `MaxNameLength` caractères max). Possédé par `Game`, accessible via
  `context.DataSources`.

## Utilisation

Côté producteur, la source est un membre et s'enregistre :

```cpp
ValueDataSource<int> m_health{};

context.DataSources.Register("player.health", m_health);
m_health.Set(currentHealth);
```

Côté lecteur, on cherche la source puis on s'abonne :

```cpp
DataSource<int> *health = context.DataSources.Find<int>("player.health");
if (health != nullptr) {
  health->Subscribe(*this);
}
```

`Find<T>` renvoie `nullptr` si le nom est inconnu et appelle `Fatal` si la
source existe avec un autre type de valeur.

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
