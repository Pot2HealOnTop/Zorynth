# Data sources

Les data sources (`src/data/`) permettent au World (components) et à l'UI de
s'échanger des valeurs sans se connaître. Une source n'appartient ni au World
ni à l'UI : c'est le registre qui la possède. Le premier qui demande une clé
crée la source ; chacun garde un accès, et la source vit tant qu'il en reste
un. Un côté peut donc être détruit sans casser l'autre.

## Briques

- `DataSourceBase` : partie non template. Gère les listeners abonnés (au plus
  `MaxListeners`), `Notify()` (protégé), l'identité du type de valeur et le
  nombre d'accès (`GetUseCount()`).
- `IDataSourceListener` : à implémenter pour être prévenu,
  `OnDataSourceChanged(const DataSourceBase &source)`.
- `DataSource<T>` : ce que voient les lecteurs. `GetValue()` + abonnement, pas
  de setter.
- `ValueDataSource<T>` : source simple modifiable. `Set(value)` ne notifie que
  si la valeur change (comparaison `==`).
- `ConstantDataSource<T>` : valeur fixe donnée à la construction, ne notifie
  jamais. Sert à passer une constante là où une `DataSource<T>` est attendue
  (paramètre d'une source calculée, liaison d'un élément d'UI).
- `FilteredDataSource<TResult, TParams...>` : valeur calculée par une fonction
  statique à partir de N sources paramètres (voir
  [Sources filtrées](#sources-filtrées)).
- `DataSourceKey<T>` : clé typée d'une source, construite à la compilation à
  partir de son nom (hash FNV-1a 64 bits, comme `AssetKey`). Le registre
  compare des entiers ; le nom ne sert qu'aux messages d'erreur.
- `DataSourceHandle<T>` : accès en lecture compté (`Get()` ou `->` donne la
  `DataSource<T>`). Copier un accès ajoute un usage, le détruire ou `Reset()`
  l'enlève.
- `ValueDataSourceHandle<T>` : pareil, mais donne la `ValueDataSource<T>` pour
  pouvoir appeler `Set`.
- `DataSourceRegistry` : possède les sources, par clé (au plus `MaxSources`).
  Possédé par `Game`, accessible via `context.DataSources`.

## Utilisation

La clé se déclare une fois, partagée par tous ceux qui utilisent la source :

```cpp
constexpr DataSourceKey<float> PlayerHealth{"player.health"};
```

Côté écriture, on garde un accès en écriture :

```cpp
ValueDataSourceHandle<float> m_health;

m_health = context.DataSources.AcquireValue(PlayerHealth);
m_health->Set(currentHealth);
```

Côté lecture, on garde un accès et on s'abonne :

```cpp
DataSourceHandle<float> m_health;

m_health = context.DataSources.Acquire(PlayerHealth);
m_health->Subscribe(*this);
const float health = m_health->GetValue();
```

- `Acquire` et `AcquireValue` créent la source si elle n'existe pas encore :
  une `ValueDataSource<T>` à la valeur par défaut de `T`. L'ordre entre
  écrivain et lecteurs n'a donc pas d'importance.
- `AcquireValue` appelle `Fatal` si la source existe mais n'est pas une
  `ValueDataSource<T>`.
- Une clé déjà utilisée avec un autre type de valeur, ou deux noms qui donnent
  le même hash : `Fatal`.
- `Contains(key)` dit si la source existe en ce moment.

## Liaison (`DataSourceBinding<T>`)

`DataSourceBinding<T>` (`src/data/DataSourceBinding.h`) est le moyen simple
de lire une source depuis un objet qui l'affiche, typiquement un élément
d'UI. On le garde en membre ; il s'abonne lui-même et note les changements,
et l'objet applique la valeur quand il veut (dans son `Update`) :

```cpp
DataSourceBinding<float> m_progress;

m_progress.Bind(context.DataSources.Acquire(PlayerHealth));

if (m_progress.ConsumeChange()) {
  SetProgress(m_progress.GetValue());
}
```

- `Bind(access)` garde l'accès : la source du registre vit tant que la
  liaison existe.
- `Bind(source)` lie une source possédée par l'appelant (une
  `ConstantDataSource` membre, par exemple) ; elle doit vivre plus longtemps
  que la liaison.
- Juste après `Bind`, `ConsumeChange()` renvoie vrai une fois, pour appliquer
  la valeur de départ.
- `Unbind()` (ou un nouveau `Bind`, ou la destruction de la liaison) se
  désabonne et lâche l'accès.

## Valeur liable (`BindableValue<T>`)

`BindableValue<T>` (`src/data/BindableValue.h`) est un champ qui vaut soit une
valeur brute, soit une source déclarée par nom (voir
[Accès par nom](#accès-par-nom)), dont on peut extraire un champ de data asset
(voir [Extraire un champ](#extraire-un-champ)) puis qu'on peut passer par un
filtre enregistré par nom (voir [Filtres par nom](#filtres-par-nom)). Il est fait
pour être décrit en YAML (voir
[format-yaml.md](format-yaml.md#valeurs-liables)) :

```cpp
BindableValue<std::string> m_string;

visitor.Field("string", m_string);

m_string.Bind(context.DataSources, context.Assets);

if (m_string.ConsumeChange()) {
  ApplyString(m_string.GetValue());
}
```

- `SetValue(valeur)` donne une valeur brute, `SetSource(source, champ,
  filtre)` une source (champ ou filtre vide : pas de champ, pas de filtre).
- `Bind(registre, assets)` résout le champ : valeur brute liée à une
  `ConstantDataSource` interne, ou source acquise par `AcquireDeclared` ; le
  champ extrait et la source filtrée sont créés et possédés par la valeur.
  Source, champ ou filtre inconnu, ou types incompatibles : `Fatal`.
- Comme `DataSourceBinding`, `ConsumeChange()` renvoie vrai une fois après
  `Bind`, puis à chaque changement ; `GetValue()` donne la valeur liée, ou la
  valeur brute avant `Bind`.
- `Unbind()` (ou la destruction) se désabonne et lâche les accès : à appeler
  dans le `CleanUp` de l'objet, avant que le registre ne collecte.
- `FindBindingError(source, champ, filtre, type)` renvoie le message d'erreur
  d'une liaison invalide (vide si elle est valide), sans rien créer.
- `FindWritableSourceError(source, type, portée)` fait de même pour une source
  qu'on veut écrire (paramètre écrit d'une commande d'UI) : source inconnue,
  d'un autre type, ou calculée par un filtre.

### Sources inscriptibles

Seule une source simple (`ValueDataSource<T>`) s'écrit. Une source filtrée
est calculée à partir de ses paramètres : on écrit dans ses paramètres.

- `DataSourceDeclaration::IsWritable()` : vrai pour `DataSourceRegistration`
  et les sources simples d'un `*.sources.yaml`, faux pour les sources
  filtrées (`FilteredDataSourceRegistration`,
  `FilteredDataSourceDeclaration`).
- Pour une source locale : `LocalDataSources::IsWritable(nom)` et
  `IDataSourceScope::IsLocalWritable(nom)`, qui cherche dans l'élément puis
  ses ancêtres, comme `FindLocalType`.

`DataSourceRegistry::AcquireDeclared(nom)` donne un accès non typé
(`DataSourceAccess`, `GetSource()` renvoie la `DataSourceBase`) à une source
déclarée : c'est ainsi qu'une valeur liable acquiert le paramètre de son
filtre, dont le type n'est connu qu'à l'exécution.

## Sources filtrées

Une `FilteredDataSource<TResult, TParams...>` (`src/data/FilteredDataSource.h`)
calcule sa valeur avec une fonction statique
`TResult Fonction(const TParams &...)` appliquée aux valeurs de ses sources
paramètres. Elle s'abonne à ses paramètres, recalcule quand l'un change et ne
notifie que si le résultat change (comparaison `==`). Celui qui la lit ne voit
qu'une `DataSource<TResult>` : il ne connaît ni la fonction ni les paramètres.

Dans le registre, elle se déclare par une `FilteredDataSourceKey`
(`src/data/FilteredDataSourceKey.h`), qui contient son nom, la fonction et les
clés des paramètres :

```cpp
float ComputeRatio(const float &value, const float &maximum) {
  return maximum > 0.f ? value / maximum : 0.f;
}

constexpr FilteredDataSourceKey<float, float, float> PlayerHealthRatio{
    "player.health_ratio", ComputeRatio, PlayerHealth, PlayerMaxHealth};

DataSourceHandle<float> ratio = context.DataSources.Acquire(PlayerHealthRatio);
```

- Le premier `Acquire` avec cette clé crée la source filtrée ; elle demande
  elle-même ses paramètres au registre et garde un accès à chacun (ils sont
  créés s'ils n'existent pas encore).
- Une fois créée, on peut aussi la lire avec sa clé simple :
  `Acquire(PlayerHealthRatio.GetKey())`.
- Si la clé existe déjà sous une autre forme (une `ValueDataSource` créée par
  un `Acquire` simple avant), `Acquire` avec la clé filtrée appelle `Fatal`.
- Les paramètres d'une clé filtrée sont des clés simples : une source filtrée
  paramètre d'une autre doit déjà exister (acquise avant) pour être utilisée
  telle quelle.

Elle peut aussi être un simple objet local, possédé par celui qui l'utilise,
avec des sources de l'appelant comme paramètres (par exemple des
`ConstantDataSource`), qui doivent vivre plus longtemps qu'elle :

```cpp
ConstantDataSource<float> m_maximum{100.f};
FilteredDataSource<float, float, float> m_ratio{ComputeRatio, m_value,
                                                m_maximum};
```

### Filtres par nom

Une fonction de filtre peut être enregistrée sous un nom, depuis son `.cpp`,
en une ligne (`src/data/DataSourceFilter.h`) ; les types sont déduits de la
fonction :

```cpp
namespace {
DATA_SOURCE_FILTER("level_label", FormatLevel, std::string, const int &level) {
  return "Niveau " + std::to_string(level);
}
} // namespace
```

`DATA_SOURCE_FILTER(nom, fonction, type de retour, paramètres...)` déclare
la fonction, l'enregistre sous `nom` puis ouvre sa définition.

On la retrouve ensuite par son nom, sans connaître ses types à la compilation,
pour créer une source filtrée locale :

```cpp
const DataSourceFilter *filter = DataSourceFilter::Find("level_label");
DataSourceBase *params[] = {&level.Get()};
std::unique_ptr<DataSourceBase> label = filter->CreateSource(params, 1);
```

- `Find(nom)` renvoie `nullptr` si aucun filtre n'a ce nom ; `GetCount()` et
  `Get(index)` les parcourent (au plus 64 filtres).
- `GetResultType()`, `GetParamCount()` et `GetParamType(index)` décrivent ses
  types, à comparer avec `GetDataSourceTypeId<T>()` ou
  `DataSourceBase::GetValueType()` avant de lire la source créée en
  `DataSource<T>`.
- `CreateSource(params, count)` crée une `FilteredDataSource` possédée par
  l'appelant, abonnée aux paramètres, qui doivent vivre plus longtemps
  qu'elle. Mauvais nombre de paramètres, paramètre nul ou d'un autre type de
  valeur : `Fatal`.
- `CreateSource(accès, count)` fait de même avec des accès
  (`DataSourceAccess`, par exemple venus de `AcquireDeclared`) : la source
  créée garde une copie des accès, donc ses paramètres vivent au moins aussi
  longtemps qu'elle. `DataSourceAccess::As<T>()` donne l'accès typé
  (`Fatal` si la source a un autre type de valeur).
- De 1 à `DataSourceFilter::MaxParams` (4) paramètres ; un nom enregistré
  deux fois : `Fatal` au démarrage.

## Types de valeur par nom

Pour créer une source dont le type n'est connu qu'à l'exécution (lu dans un
fichier YAML), les types de valeur sont enregistrés sous un nom, en une ligne
(`src/data/DataSourceValueType.h`) :

```cpp
REGISTER_DATA_SOURCE_VALUE_TYPE(float, float);
REGISTER_DATA_SOURCE_VALUE_TYPE(texture,
                                zorynth::AssetHandle<zorynth::TextureAsset>);
```

Le premier argument est le nom (un identifiant), le reste le type C++.

```cpp
const DataSourceValueType *type = DataSourceValueType::Find("float");
std::unique_ptr<DataSourceBase> source = type->CreateValue(visitor, "value");
```

- `CreateValue(visitor, champ)` crée une `ValueDataSource<T>` possédée par
  l'appelant, dont la valeur de départ est lue dans le champ donné (valeur par
  défaut de `T` si le champ est absent), comme tout champ décrit (voir
  [format-yaml.md](format-yaml.md)).
- `Find(nom)` et `FindByValueType(type)` renvoient `nullptr` si rien ne
  correspond ; `GetCount()` et `Get(index)` les parcourent (au plus 32).
- Un nom enregistré deux fois, ou un type de valeur qui a déjà un nom :
  `Fatal` au démarrage.

Types enregistrés (`src/data/DataSourceValueTypes.cpp`) :

| Nom         | Type C++                      |
| ----------- | ----------------------------- |
| `float`     | `float`                       |
| `int`       | `int`                         |
| `bool`      | `bool`                        |
| `string`    | `std::string`                 |
| `texture`   | `AssetHandle<TextureAsset>`   |
| `font`      | `AssetHandle<FontAsset>`      |
| `animation` | `AssetHandle<AnimationAsset>` |
| `ui`        | `AssetHandle<UIAsset>`        |

### Data source assets

Une data source asset est une source dont la valeur est un asset
(`AssetHandle<T>`) : elle pointe vers l'asset, et l'UI peut l'afficher
(texture d'un panneau) ou, pour un data asset, en extraire les champs. Elle se
crée comme toute source simple, avec le type de l'asset ; la valeur se lit
comme un champ `AssetHandle<T>`, par le chemin de l'asset (voir
[format-yaml.md](format-yaml.md#références-dasset)), qui doit être du bon
type :

```yaml
value: assets/animations/knight_walk.animation.yaml
```

Elle peut aussi être déclarée en C++ (par exemple une
`DataSourceKey<AssetHandle<TextureAsset>>`) quand le gameplay choisit l'asset.
Pour un nouveau type d'asset, ajouter une ligne dans
`src/data/DataSourceValueTypes.cpp`.

### Extraire un champ

Une liaison peut lire un champ du data asset que contient une source, avec la
clé `field` : le nom du champ dans le `Describe` de l'asset.

```yaml
sources:
  demo.animation:
    type: animation
    value: assets/animations/knight_walk.animation.yaml
children:
  sheet: {type: UIPanel, texture: {source: demo.animation, field: texture}}
```

- Marche pour tout data asset (`DataAsset<T>`) dont le type de valeur est
  enregistré, sans code par asset : le champ est trouvé en appelant le
  `Describe` de la valeur avec un visiteur (`DataAssetFieldVisitor`).
- Le champ doit être d'un type de valeur enregistré (voir
  [Types de valeur par nom](#types-de-valeur-par-nom)) : `frame_count` ou
  `texture` d'une animation, mais pas `mode` (une énumération).
- La source du champ (`AssetFieldDataSource<T>`) suit la source de l'asset :
  quand l'asset change, le champ est relu ; asset vide, valeur par défaut.
- Le filtre s'applique ensuite au champ : `{source, field, filter}`.
- Vérifié à la lecture : source qui ne contient pas de data asset, champ
  inconnu ou d'un type non enregistré, type incompatible avec le champ lié ou
  le filtre.
- En C++ : `DataSourceValueType::CreateAssetFieldSource(source, champ,
  assets)`, et `FindAssetFieldType(type de la source, champ)` pour le type du
  champ.

## Accès par nom

Une source peut aussi être retrouvée par son nom, connu seulement à
l'exécution (lu dans un fichier YAML, par exemple). Il faut pour cela la
déclarer : sa clé s'enregistre depuis un `.cpp`, en une ligne, comme les types
d'éléments d'UI (`src/data/DataSourceDeclaration.h`) :

```cpp
REGISTER_DATA_SOURCE(PlayerHealth);
REGISTER_FILTERED_DATA_SOURCE(PlayerHealthRatio);
```

```cpp
DataSourceHandle<float> ratio =
    context.DataSources.AcquireByName<float>("player.health_ratio");
```

- `AcquireByName<T>(nom)` crée la source si besoin, comme un `Acquire` avec
  la clé déclarée : une source filtrée déclarée est créée avec sa fonction et
  ses paramètres.
- Nom non déclaré, ou déclaré avec un autre type de valeur : `Fatal`.
- Un nom déclaré deux fois : `Fatal` au démarrage.
- `DataSourceDeclaration::Find(nom)` renvoie la déclaration (son nom et son
  type de valeur) ou `nullptr`, sans rien créer ; `GetCount()` et `Get(index)`
  les parcourent.
- Au plus 128 déclarations. Une déclaration détruite est retirée de la table
  (les sources déjà créées restent dans le registre).

### Déclaration à l'exécution

Une source peut aussi être déclarée pendant l'exécution, avec un nom lu dans
un fichier (`src/data/DynamicDataSourceDeclaration.h`). La déclaration est un
objet possédé par celui qui la crée ; elle existe tant que l'objet vit.

```cpp
std::string_view params[] = {"player.health", "player.max_health"};
const DataSourceFilter &ratio = *DataSourceFilter::Find("ratio");
const std::string error =
    FilteredDataSourceDeclaration::FindError(ratio, params, 2);
FilteredDataSourceDeclaration declaration("ui.health_ratio", ratio, params, 2);
```

- `FilteredDataSourceDeclaration(nom, filtre, paramètres, count)` déclare une
  source filtrée dont les paramètres sont d'autres sources déclarées, par nom,
  dans l'ordre des paramètres du filtre. Le nom et les noms des paramètres
  sont copiés.
- `FindError(filtre, paramètres, count)` renvoie le message d'erreur d'une
  déclaration invalide (nombre de paramètres, paramètre non déclaré ou d'un
  autre type), vide si elle est valide. Les paramètres sont vérifiés au moment
  de l'appel : à faire une fois toutes les déclarations d'un fichier créées.
- La source est créée par le registre au premier `AcquireByName` ou
  `AcquireDeclared` (`DataSourceRegistry::FindOrAdd`), comme une source
  déclarée en C++ ; elle garde un accès à chacun de ses paramètres.
- Un nom déjà déclaré, en C++ ou à l'exécution : `Fatal`.
  `DataSourceDeclaration::IsValidName(nom)` vérifie la forme d'un nom lu
  (minuscules, chiffres, `_` et `.`).
- Pour un autre genre de source, dériver de `DynamicDataSourceDeclaration` et
  surcharger `CreateSource(registre)`. Surcharger aussi `IsPersistent()` pour
  que le registre ne collecte jamais la source (voir
  [Durée de vie](#durée-de-vie)).

## Sources locales de l'UI

Une source que seul l'UI utilise peut être déclarée en YAML ; une source lue
ou écrite par le gameplay se déclare en C++. Dans un UI asset, la clé
`sources` d'un élément déclare des sources locales, possédées par l'élément
(`LocalDataSources`, `src/data/LocalDataSources.h`) :

```yaml
sources:
  demo.progress: {type: float, value: 0.5}
  demo.label: {filter: percent, params: [demo.progress]}
children:
  bar: {type: UIProgressBar, progress: {source: demo.progress}}
  label: {type: UIText, string: {source: demo.label}}
```

- Source simple : `type` (un type de valeur enregistré, voir
  [Types de valeur par nom](#types-de-valeur-par-nom)) et `value`, la valeur
  de départ (optionnelle). Elle est créée à la lecture de l'asset.
- Source filtrée : `filter` (un filtre enregistré) et `params`, la liste des
  noms des sources paramètres, dans l'ordre du filtre. Elle est créée à
  l'`Initialize` de l'élément et détruite à son `CleanUp`.
- Nom : minuscules, chiffres, `_` et `.` ; unique sur un même élément, au
  plus `LocalDataSources::MaxSources` (16) par élément.
- Portée : une source est visible de son élément et de ses descendants. Un
  nom (liaison d'un champ ou paramètre d'un filtre) est cherché dans les
  sources de l'élément, puis de ses ancêtres, puis parmi les sources
  déclarées globalement ; une source locale masque donc une source de même
  nom plus haut. Sur un même élément, un paramètre doit être déclaré avant la
  source filtrée qui l'utilise.
- Tout est vérifié à la lecture, donc dès `--validate` : type ou filtre
  inconnu, paramètre inconnu ou du mauvais type, liaison vers une source hors
  de portée.

### Sources passées par le créateur

Les sources qu'un élément déclare sont locales par défaut, mais celui qui le
crée (un écran qui en ouvre un autre, un élément YAML via `pass:`) peut
lui passer à la place une de ses propres sources, avant son initialisation.

```yaml
sources:
  target.value: {type: float, value: 0.25}
  target.label: {filter: percent, params: [target.value]}
```

```cpp
const Handle<UIScreen> screen = m_ui.PushScreen(layout, assets);
screen.Get().PassSource("target.value",
                        context.DataSources.AcquireDeclared("player.health"));
```

- `UIElement::PassSource(nom, accès)` passe une source globale : l'élément
  garde l'accès, la source vit au moins aussi longtemps que lui.
  `PassSource(nom, source)` passe une source quelconque, par exemple locale à
  l'ouvreur : l'élément s'y abonne, donc détruire la source avant lui est
  `Fatal`.
- La source passée remplace la source locale de ce nom pour tout le
  sous-arbre : liaisons, paramètres de commandes et sources filtrées locales
  qui la prennent en paramètre ; une source filtrée passée n'est pas recréée.
- Nom non déclaré par l'élément, autre type de valeur, ou élément déjà
  initialisé (un écran empilé l'est au prochain `Update`) : `Fatal`.
- Une source locale simple qui reçoit une source filtrée reste déclarée
  inscriptible : l'écrire (commande) est alors `Fatal` à l'exécution.
- `PassSourceByName(nom, nom de source)` passe une source par son nom,
  résolue à l'`Initialize` de l'élément : d'abord une source locale de ses
  ancêtres (abonnement), sinon une source globale (accès). C'est ce
  qu'utilise `pass:` sur un élément YAML (voir
  [assets.md](assets.md#éléments-en-yaml)).

En C++, une valeur liable se résout dans une portée avec
`Bind(registre, assets, portée)` (`IDataSourceScope` : `FindLocalType`,
`FindLocalSource` et `IsLocalWritable`), et un `YamlFieldReader` vérifie les liaisons dans la
portée donnée par `SetDataSourceScope`.

## Sources partagées de l'UI

Une source que plusieurs écrans d'UI partagent, sans que le gameplay la lise
ou l'écrive, se déclare dans un asset `*.sources.yaml`
(`DataSourcesAsset`, `src/assets/DataSourcesAsset.h`) : par exemple la
catégorie choisie dans un menu et affichée par un autre.

```yaml
menu.selected_category: {type: string, value: weapons}
menu.progress: {type: float, value: 0.5}
menu.max: {type: float, value: 2}
menu.ratio: {filter: ratio, params: [menu.progress, menu.max]}
menu.ratio_label: {filter: percent, params: [menu.ratio]}
```

- Même écriture que les [sources locales](#sources-locales-de-lui) : source
  simple `{type, value}` ou filtrée `{filter, params}`, ici avec autant de
  paramètres que le filtre en prend.
- Les sources sont globales : déclarées par nom comme une source C++
  (`DataSourcesAsset::ValueDeclaration` et `FilteredDataSourceDeclaration`),
  elles se lient de la même façon (`{source: menu.selected_category}`) et
  s'acquièrent par `AcquireDeclared`.
- Une source simple est persistante : créée au premier accès avec sa valeur
  de départ, elle n'est jamais collectée, donc garde la valeur écrite par un
  écran même quand aucun écran ne la lit. Une source filtrée est collectée
  normalement, puis recalculée.
- Un paramètre doit être déclaré avant la source qui l'utilise : plus haut
  dans le même fichier, en C++, ou dans un fichier chargé avant.
- Au plus `DataSourcesAsset::MaxSources` (32) sources par fichier.
- Vérifié au chargement, donc dès `--validate` : nom invalide ou déjà déclaré
  (en C++ comme en YAML), type ou filtre inconnu, clé inconnue, paramètre
  inconnu ou du mauvais type, mauvais nombre de paramètres.

## Sources du jeu

Les clés partagées par plusieurs parties du jeu sont déclarées dans
`src/data/PlayerDataSourceKeys.h` :

| Clé               | Nom                 | Type    | Écrite par                       |
| ----------------- | ------------------- | ------- | -------------------------------- |
| `PlayerHealth`    | `player.health`     | `float` | `PlayerHealthPublisherComponent` |
| `PlayerMaxHealth` | `player.max_health` | `float` | `PlayerHealthPublisherComponent` |
| `PlayerHealthRatio` | `player.health_ratio` | `float` | filtrée : `ComputeRatio(PlayerHealth, PlayerMaxHealth)` |
| `PlayerLowHealth` | `player.low_health` | `bool` | filtrée : `IsLowHealth(PlayerHealth, PlayerMaxHealth)` |
| `PlayerLevel`     | `player.level`      | `float` | `PlayerExperiencePublisherComponent` |
| `PlayerExperience` | `player.experience` | `float` | `PlayerExperiencePublisherComponent` |
| `PlayerRequiredExperience` | `player.required_experience` | `float` | `PlayerExperiencePublisherComponent` |
| `PlayerExperienceRatio` | `player.experience_ratio` | `float` | filtrée : `ComputeRatio(PlayerExperience, PlayerRequiredExperience)` |

Elles sont toutes déclarées par nom (voir [Accès par nom](#accès-par-nom))
dans `src/data/PlayerDataSourceKeys.cpp`.

`PlayerHealthPublisherComponent` (`{health: self}`, sur le knight) recopie à
chaque frame la vie et la vie max de son `HealthComponent` dans ces sources ;
`PlayerExperiencePublisherComponent` (`{experience: self}`) fait de même pour
le niveau et l'expérience de son `ExperienceComponent`. Les abonnés ne sont
prévenus que si une valeur change. Les sources du boss sont décrites dans
[vagues-et-tirs.md](vagues-et-tirs.md).

## Filtres du jeu

Enregistrés par nom (voir [Filtres par nom](#filtres-par-nom)), rangés par
scope dans `src/filters/<Scope>Filters.cpp`. `TextFilters.cpp`, pour
afficher des nombres dans un texte :

| Nom       | Type               | Exemple       |
| --------- | ------------------ | ------------- |
| `rounded` | `float` → `string` | `20.4` → `20` |
| `percent` | `float` → `string` | `0.75` → `75%` |

`MathFilters.cpp` : `ratio` (`float`, `float` → `float`, `ComputeRatio`,
déclaré dans `src/filters/MathFilters.h` pour servir aussi à la clé
`player.health_ratio`) : valeur divisée par le maximum, `0` si le maximum
n'est pas positif. `low_health` (`float`, `float` → `bool`, `IsLowHealth`,
pour `player.low_health`) : vrai si la vie est sous `LowHealthRatio` (30 %)
de la vie max.

`LogicFilters.cpp` : `not` (`bool` → `bool`), l'inverse de la valeur. Le HUD
s'en sert pour n'afficher qu'un des deux portraits du chevalier :

```yaml
portrait: {visible: {source: player.low_health, filter: not}}
wounded_portrait: {visible: {source: player.low_health}}
```

## Durée de vie

- Une source sans accès n'est pas détruite tout de suite :
  `DataSourceRegistry::CollectUnused()`, appelé par `Game` à chaque frame
  après l'update de la scène, libère les sources qui n'ont plus d'accès. Une
  source n'est donc jamais détruite pendant qu'elle notifie, et un accès
  repris dans la même frame retrouve la même source et sa valeur.
- Une source libérée puis redemandée est recréée avec la valeur par défaut.
- Exception : une source créée depuis une déclaration persistante
  (`DynamicDataSourceDeclaration::IsPersistent`, comme les sources simples
  d'un `*.sources.yaml`) n'est jamais collectée.
- S'abonner demande de garder un accès : un listener se désabonne
  (`Unsubscribe`) avant de lâcher son accès, en général dans son `CleanUp`.
- Une source détruite alors que des listeners y sont encore abonnés : `Fatal`.
- Un listener détruit alors qu'il est encore abonné : `Fatal`.

## Évolutions prévues

D'autres implémentations de `DataSource<T>` pourront venir plus tard sans
changer les lecteurs : listes de sources, agrégats.
