#ifndef __CONTACT_HEAL_COMPONENT
#define __CONTACT_HEAL_COMPONENT

#include "abilities/Heal.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"
#include "physics/CollisionChannel.h"
#include <memory>
#include <utility>

namespace zorynth {
class ColliderComponent;

class ContactHealComponent : public Component, public ICollisionListener {
public:
  explicit ContactHealComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetCollider(Handle<ColliderComponent> collider);
  Handle<ColliderComponent> GetCollider() { return m_collider; }
  Handle<const ColliderComponent> GetCollider() const { return m_collider; }

  void SetTargetChannel(physics::CollisionChannel channel) {
    m_targetChannel = channel;
  }
  physics::CollisionChannel GetTargetChannel() const { return m_targetChannel; }

  void SetHeal(std::unique_ptr<Heal> heal) { m_heal = std::move(heal); }

  void OnHit(const CollisionEvent &event) override;

private:
  Handle<ColliderComponent> m_collider;
  physics::CollisionChannel m_targetChannel = physics::CollisionChannel::World;
  std::unique_ptr<Heal> m_heal;
};
} // namespace zorynth

#endif // __CONTACT_HEAL_COMPONENT
