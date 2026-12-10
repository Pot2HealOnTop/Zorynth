#ifndef __PULSE_ATTACK_COMPONENT
#define __PULSE_ATTACK_COMPONENT

#include "abilities/Damage.h"
#include "components/AttackComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <memory>

namespace zorynth {
class PulseAttackComponent : public AttackComponent {
public:
  explicit PulseAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  bool Trigger() override;
  bool IsAttacking() const override { return false; }
  sf::Time GetDuration() const override { return sf::Time::Zero; }
  sf::Angle GetStartAngle() const override { return sf::Angle::Zero; }
  sf::Angle GetSweptArc() const override { return sf::degrees(360.f); }
  Damage *GetDamage() override { return m_damage.get(); }
  void SetCooldown(sf::Time cooldown) override { SetInterval(cooldown); }
  sf::Time GetCooldown() const override { return m_interval; }

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<TargetSensorComponent> GetSensor() { return m_sensor; }
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }

private:
  void HitSensedTargets();

  Handle<TargetSensorComponent> m_sensor;
  std::unique_ptr<Damage> m_damage;
  sf::Time m_interval = sf::seconds(0.5f);
  sf::Time m_elapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __PULSE_ATTACK_COMPONENT
