#ifndef __SLOW_MOTION_ON_DAMAGED_COMPONENT
#define __SLOW_MOTION_ON_DAMAGED_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class TimeScaler;

class SlowMotionOnDamagedComponent : public Component, public IHealthListener {
public:
  explicit SlowMotionOnDamagedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetScale(float scale);
  float GetScale() const { return m_scale; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

private:
  Handle<HealthComponent> m_health;
  float m_scale = 1.f;
  sf::Time m_duration = sf::Time::Zero;
  TimeScaler *m_time = nullptr;
};
} // namespace zorynth

#endif // __SLOW_MOTION_ON_DAMAGED_COMPONENT
