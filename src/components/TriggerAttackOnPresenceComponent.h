#ifndef __TRIGGER_ATTACK_ON_PRESENCE_COMPONENT
#define __TRIGGER_ATTACK_ON_PRESENCE_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class AttackComponent;
class TargetSensorComponent;

class TriggerAttackOnPresenceComponent : public Component {
public:
  explicit TriggerAttackOnPresenceComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetAttack(Handle<AttackComponent> attack);
  Handle<AttackComponent> GetAttack() { return m_attack; }
  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<TargetSensorComponent> GetSensor() { return m_sensor; }
  void SetPresenceTime(sf::Time presenceTime);
  sf::Time GetPresenceTime() const { return m_presenceTime; }
  sf::Time GetPresenceElapsed() const { return m_presenceElapsed; }

private:
  Handle<AttackComponent> m_attack;
  Handle<TargetSensorComponent> m_sensor;
  sf::Time m_presenceTime = sf::seconds(2.f);
  sf::Time m_presenceElapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __TRIGGER_ATTACK_ON_PRESENCE_COMPONENT
