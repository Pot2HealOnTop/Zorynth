#ifndef __CONTACT_DAMAGE_COMPONENT
#define __CONTACT_DAMAGE_COMPONENT

#include "abilities/Damage.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"
#include "physics/CollisionChannel.h"
#include <memory>
#include <utility>

namespace zorynth {
class ColliderComponent;

class ContactDamageComponent : public Component, public ICollisionListener {
public:
  static constexpr int MaxContacts = 4;
  static constexpr float DefaultInterval = 0.5f;

  explicit ContactDamageComponent(Handle<Entity> owner);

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

  void SetDamage(std::unique_ptr<Damage> damage) {
    m_damage = std::move(damage);
  }

  void OnHit(const CollisionEvent &event) override;
  void OnHitEnd(const CollisionEvent &event) override;

  void SetInterval(float interval);
  float GetInterval() const { return m_interval; }
  Damage *GetDamage() { return m_damage.get(); }

private:
  struct Contact {
    Handle<HealthComponent> Health;
    float Timer = 0.f;
  };

  void RemoveContact(int index);
  sf::Vector2f DirectionToward(Handle<HealthComponent> health) const;

  Handle<ColliderComponent> m_collider;
  physics::CollisionChannel m_targetChannel = physics::CollisionChannel::World;
  std::unique_ptr<Damage> m_damage;
  float m_interval = DefaultInterval;
  Contact m_contacts[MaxContacts]{};
  int m_contactCount = 0;
};
} // namespace zorynth

#endif // __CONTACT_DAMAGE_COMPONENT
