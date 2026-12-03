#ifndef __CONTACT_HEAL_COMPONENT
#define __CONTACT_HEAL_COMPONENT

#include "abilities/Heal.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"
#include "physics/CollisionChannel.h"
#include <memory>

namespace zorynth {
class ColliderComponent;

class ContactHealComponent : public Component, public ICollisionListener {
public:
  ContactHealComponent(Handle<Entity> owner, Handle<ColliderComponent> collider,
                       physics::CollisionChannel targetChannel,
                       std::unique_ptr<Heal> heal);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void OnHit(const CollisionEvent &event) override;

private:
  Handle<ColliderComponent> m_collider;
  physics::CollisionChannel m_targetChannel;
  std::unique_ptr<Heal> m_heal;
};
} // namespace zorynth

#endif // __CONTACT_HEAL_COMPONENT
