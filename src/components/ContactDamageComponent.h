#ifndef __CONTACT_DAMAGE_COMPONENT
#define __CONTACT_DAMAGE_COMPONENT

#include "abilities/Damage.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"
#include "physics/CollisionChannel.h"
#include <memory>

namespace zorynth {
class ColliderComponent;

class ContactDamageComponent : public Component, public ICollisionListener {
public:
  static constexpr int MaxContacts = 4;
  static constexpr float DefaultInterval = 0.5f;

  ContactDamageComponent(Handle<Entity> owner,
                         Handle<ColliderComponent> collider,
                         physics::CollisionChannel targetChannel,
                         std::unique_ptr<Damage> damage);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void OnHit(const CollisionEvent &event) override;
  void OnHitEnd(const CollisionEvent &event) override;

  void SetInterval(float interval);
  float GetInterval() const { return m_interval; }

private:
  struct Contact {
    Handle<HealthComponent> Health;
    float Timer = 0.f;
  };

  void RemoveContact(int index);

  Handle<ColliderComponent> m_collider;
  physics::CollisionChannel m_targetChannel;
  std::unique_ptr<Damage> m_damage;
  float m_interval = DefaultInterval;
  Contact m_contacts[MaxContacts]{};
  int m_contactCount = 0;
};
} // namespace zorynth

#endif // __CONTACT_DAMAGE_COMPONENT
