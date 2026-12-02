#ifndef __ICOLLISION_LISTENER
#define __ICOLLISION_LISTENER

#include "core/CollisionEvent.h"

namespace zorynth {
// À implémenter par un ZObject (composant ou entité) puis à abonner via
// PhysicsManager::Subscribe. Toutes les méthodes sont optionnelles.
class ICollisionListener {
public:
  virtual ~ICollisionListener() = default;

  virtual void OnHit(const CollisionEvent &) {}
  virtual void OnHitEnd(const CollisionEvent &) {}
  virtual void OnBeginOverlap(const CollisionEvent &) {}
  virtual void OnStayOverlap(const CollisionEvent &) {}
  virtual void OnEndOverlap(const CollisionEvent &) {}
  virtual void OnSleep(const CollisionEvent &) {}
  virtual void OnWake(const CollisionEvent &) {}
};
} // namespace zorynth

#endif // __ICOLLISION_LISTENER
