# Physique

## Deux couches

- `physics::PhysicsScene` (`src/physics/`) : moteur 2D autonome, sans
  entités ni components. Bodies identifiés par `BodyId`, grille spatiale,
  pas fixe, résolution des contacts, requêtes, événements bruts.
- `PhysicsManager` (`src/core/PhysicsManager.h`) : pont entre la scène et les
  `ColliderComponent`. Il possède la `PhysicsScene`, synchronise les poses et
  traduit les événements en `CollisionEvent`. Un par `World`, accessible via
  `context.Physics`.

## Colliders

`ColliderComponent` est abstrait ; les formes concrètes sont
`CircleColliderComponent` (`radius`), `BoxColliderComponent` (`half_extents`)
et `CapsuleColliderComponent` (`half_length`, `radius`).

Le collider s'enregistre auprès du `PhysicsManager` dans son `Initialize` et
se désinscrit dans son `CleanUp`. Champs communs :

| Champ                     | Rôle                                                      |
| ------------------------- | --------------------------------------------------------- |
| `transform`               | `Transform` suivi (doit appartenir à la même entité)      |
| `offset`                  | décalage local, tourné avec la transform                  |
| `mobility`                | `static` ou `movable`, figée une fois enregistré          |
| `trigger`                 | un contact `Block` devient `Overlap`                      |
| `channel`                 | canal du collider                                         |
| `blocks` / `overlaps`     | canaux bloqués / traversés avec événement                 |
| `weight`                  | partage de la correction entre deux mobiles (> 0)         |
| `generate_overlap_events` | active les événements d'overlap                           |
| `generate_stay_events`    | ajoute un événement à chaque pas tant que l'overlap dure  |
| `enabled`                 | désactive le body sans le détruire                        |
| `bullet`                  | balayage du déplacement pour les objets rapides           |

```yaml
CircleColliderComponent:
  transform: self
  radius: 12
  channel: enemy
  blocks: [world, player, enemy]
  overlaps: [player_projectile]
  generate_overlap_events: true
```

## Canaux et profils

Les canaux sont définis dans `src/physics/CollisionChannel.h` : `world`,
`player`, `enemy`, `player_projectile`, `enemy_projectile`, `pickup`, `boss`
(16 au maximum). `boss` porte un boss tant qu'il est intouchable : les armes
du joueur ne visent que `enemy`, seuls les projectiles renvoyés visent `boss`.

Un `CollisionProfile` = un canal + une réponse par canal (`Ignore`,
`Overlap`, `Block`). En YAML, un canal absent de `blocks` et `overlaps` est
ignoré ; un canal ne peut pas être dans les deux listes.

Pour une paire A / B, la réponse est le **minimum** de la réponse de A envers
le canal de B et de celle de B envers le canal de A (`Ignore` < `Overlap` <
`Block`). Il faut donc que les deux côtés soient d'accord pour bloquer. Si
l'un des deux est `trigger`, un `Block` devient `Overlap`.

Des profils prêts à l'emploi existent côté C++ dans `physics::profile`
(`StaticWorld`, `Player`, `Enemy`, `PlayerProjectile`, `EnemyProjectile`,
`Pickup`, `Trigger`) ; `StaticWorld` est le profil par défaut d'un collider.

`SetChannel` change le canal d'un collider en jeu.
`OverrideParentChannelComponent` (`{transform: self, channel: enemy}`), posé
sur une entité enfant, change le canal du collider de son parent tant qu'elle
existe et remet l'ancien à son `CleanUp` : une phase de boss rend ainsi le
boss attaquable.

## Mobilité et déplacement

- `static` : le body ne bouge que sur changement explicite
  (`SetTransform`, `SetOffset`). Les statiques ne sont pas parcourus à chaque
  frame.
- `movable` : à chaque `Step`, le manager pousse la pose de la `Transform` et
  la vitesse voulue (`SetDesiredVelocity`) vers la scène, puis récupère la
  position résolue dans la `Transform`.

On ne déplace donc pas un mobile en écrivant sa position à chaque frame : on
fixe sa vitesse voulue sur le collider. Après un pas physique,
`ConsumeVelocityFeedback` renvoie une seule fois la vitesse effective (après
collisions). C'est ce que fait `MovementComponent`.

La scène avance à pas fixe (`Settings::FixedDelta`, 1/60 s par défaut, au
plus `MaxSubSteps` sous-pas par frame).

## Événements de collision

Pour recevoir des événements, un `ZObject` (en pratique un component)
implémente `ICollisionListener` et s'abonne à un collider :

```cpp
class ContactDamageComponent : public Component, public ICollisionListener {
  void OnHit(const CollisionEvent &event) override;
  void OnHitEnd(const CollisionEvent &event) override;
};

context.Physics.Subscribe(m_collider, HandleOf(*this));
context.Physics.Unsubscribe(m_collider, HandleOf(*this));
```

- Méthodes toutes optionnelles : `OnHit`, `OnHitEnd`, `OnBeginOverlap`,
  `OnStayOverlap`, `OnEndOverlap`, `OnSleep`, `OnWake`.
- Au plus `ColliderComponent::MaxListeners` abonnés par collider ; penser à
  `Unsubscribe` dans `CleanUp`.
- Les contacts `Block` produisent toujours `Hit` / `HitEnd`. Les
  overlaps ne produisent d'événements que si **les deux** colliders ont
  `generate_overlap_events` ; `StayOverlap` demande en plus
  `generate_stay_events` sur l'un d'eux.
- Les événements sont distribués après `Step`, pendant
  `PhysicsManager::DispatchEvents`, une fois pour chaque collider de la paire.
  `CollisionEvent` est vu depuis le receveur : `Self`, `Other`, `OtherEntity`,
  `Normal` (de `Other` vers `Self`), `Depth`, `Point`, `RelativeVelocity`.
  `Other` peut être invalide si l'autre collider vient d'être détruit.

## Requêtes

Requêtes synchrones du `PhysicsManager` (interdites pendant `Step`), avec un
`CollisionQueryFilter` (`ChannelMask`, `IncludeTriggers`, `IncludeSleeping`,
`IgnoredCollider`) :

- `Raycast` / `RaycastAll` -> `RaycastResult` (collider, entité, point,
  normale, distance) ;
- `OverlapCircle` / `OverlapBox` -> `OverlapResult` (collider, entité).

Les résultats sont écrits dans un buffer fourni par l'appelant (au plus
`MaxQueryResults`). Exemple : `TargetSensorComponent` utilise
`OverlapCircle`.

## Debug

En debug seulement, `F1` (action `ToggleDebugPhysics`) affiche les formes des
colliders par-dessus le rendu (`PhysicsManager::DrawDebug`). Le dessin
(`PhysicsScene::DrawDebug`, `IDebugRenderer`, `PhysicsDebugRenderer`) est dans
`src/debug/` et n'existe pas en release (voir
[Code de debug](architecture.md#code-de-debug)).
