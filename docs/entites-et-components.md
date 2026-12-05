# Entités et components

## ZObject, Handle et OwningHandle

Entités, components et assets dérivent de `ZObject` et vivent dans un
`ZObjectRegistry` (tableau de slots avec numéro de génération, capacité
`MaxObjects`). On ne les manipule jamais par pointeur brut :

- `OwningHandle<T>` : possession unique (non copiable, déplaçable). Créé avec
  `OwningHandle<T>::Create(registry, args...)`. `Reset()` ou la destruction du
  handle détruit l'objet dans le registry.
- `Handle<T>` : référence faible, copiable. Devient invalide dès que l'objet
  est détruit (la génération du slot change).
  - toujours tester `IsValid()` avant `Get()` : `Get()` sur un handle invalide
    déclenche un `Fatal` ;
  - `Cast<U>()` fait un `dynamic_cast` et renvoie un handle vide en cas
    d'échec ;
  - `HandleOf(*this)` obtient le handle d'un objet depuis l'intérieur.

## Entity

`Entity` (`src/core/Entity.h`) est `final` : on ne la dérive pas, tout son
comportement vient de ses components (au plus `Entity::MaxComponents`).

- `AddComponent<T>(args...)` crée le component et le possède. Renvoie un
  handle vide si l'entité a déjà un component de type `T` (ou dérivé de `T`).
- `GetComponent<T>()` / `HasComponent<T>()` : recherche par `dynamic_cast`,
  donc `GetComponent<ColliderComponent>()` trouve aussi un
  `CircleColliderComponent`.
- `FindComponents(isInstance, found)` renvoie tous les components qui
  satisfont un prédicat.
- `RemoveComponent<T>()` / `RemoveComponent(handle)` : retrait différé (voir
  plus bas). Seuls les components ajoutés avec `AddComponent` peuvent être
  retirés.
- `Destroy()` demande la destruction au `World` ; `IsValid()` devient faux
  dès que la destruction est demandée.
- `GetWorld()` donne accès au `World` (spawn, managers, assets).

## Component

`Component` (`src/core/Component.h`) impose trois méthodes :

```cpp
virtual void Initialize(const GameContext &context) = 0;
virtual void Update(const GameContext &context) = 0;
virtual void CleanUp(const GameContext &context) = 0;
```

et propose `Describe(FieldVisitor &)` pour exposer ses champs au YAML (voir
[format-yaml.md](format-yaml.md)). `GetOwner()` renvoie le `Handle<Entity>`
propriétaire.

Un component = une responsabilité. Pour référencer un autre component, garder
un `Handle<T>` (souvent rempli depuis le YAML, ex. `transform: self`).

## Cycle de vie

- **Ajout** : un component ajouté n'est pas initialisé tout de suite.
  `Initialize` est appelé à l'initialisation de l'entité, ou pendant
  `Entity::Update` (avant et après la mise à jour des components) pour ceux
  ajoutés en cours de partie.
- **Update** : les components initialisés sont mis à jour dans leur ordre
  d'ajout.
- **Retrait** : `RemoveComponent` marque le component ; il est retiré au
  prochain passage de `Entity::Update` (au début ou à la fin), avec appel de
  `CleanUp` s'il avait été initialisé. Un component marqué n'est plus trouvé
  par `GetComponent`.
- **CleanUp de l'entité** : `CleanUp` est appelé sur les components en ordre
  inverse d'initialisation, puis ils sont détruits.

## Spawn et destruction dans le World

`World` (`src/core/World.h`) gère les entités avec des files d'attente pour ne
jamais modifier la liste pendant qu'on la parcourt :

- `World::Spawn()` crée une entité vide et renvoie son handle immédiatement.
  On peut lui ajouter des components tout de suite. Elle rejoint le monde (et
  ses components sont initialisés) au `FlushSpawn` suivant : fin de
  `World::Update`, ou `World::Initialize` au démarrage.
- `World::Spawn(AssetHandle<EntityAsset>)` crée l'entité à partir d'un entity
  asset : components ajoutés et champs YAML appliqués immédiatement,
  initialisation au `FlushSpawn` suivant comme ci-dessus.
- `World::Destroy(handle)` (ou `Entity::Destroy()`) marque l'entité ; elle
  n'est plus mise à jour et est détruite au `FlushDestroy` de la fin de frame,
  après `CleanUp`. Une entité détruite avant d'avoir rejoint le monde est
  supprimée sans `Initialize` ni `CleanUp`.

Exemple depuis un component :

```cpp
World &world = GetOwner().Get().GetWorld();
const Handle<Entity> spawned = world.Spawn(m_entityAsset);
```

## Créer un nouveau component

1. Créer `src/components/XxxComponent.h/.cpp`, classe dérivée de `Component`
   (ou de `RenderableComponent` / `ColliderComponent`), constructeur
   `explicit XxxComponent(Handle<Entity> owner)`.
2. Implémenter `Initialize`, `Update`, `CleanUp` (corps vides si rien à faire).
   S'enregistrer auprès des managers dans `Initialize` et se désinscrire dans
   `CleanUp`.
3. Implémenter `Describe(FieldVisitor &visitor)` pour chaque champ réglable
   depuis le YAML. Passer par les setters quand ils valident la valeur :

   ```cpp
   void zorynth::XxxComponent::Describe(FieldVisitor &visitor) {
     float speed = m_speed;
     visitor.Field("speed", speed);
     SetSpeed(speed);
   }
   ```

   Un component dérivé appelle d'abord `Parent::Describe(visitor)`.
4. Auto-enregistrer le type dans le `.cpp`, dans le namespace anonyme. Le nom
   est celui utilisé comme clé dans le YAML :

   ```cpp
   namespace {
   const zorynth::ComponentRegistration<zorynth::XxxComponent>
       Registration("XxxComponent");
   } // namespace
   ```

   Aucune table centrale à modifier : le makefile compile tous les `.cpp` de
   `src/` et l'objet statique enregistre le type dans `ComponentRegistry` au
   démarrage. Le component doit être concret et constructible avec seulement
   son owner.
