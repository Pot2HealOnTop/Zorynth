#ifndef __SPIN_ATTACK_COMPONENT
#define __SPIN_ATTACK_COMPONENT

#include "abilities/Damage.h"
#include "components/AttackComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <memory>

namespace zorynth {
class OrbitComponent;

class SpinAttackComponent : public AttackComponent {
public:
  explicit SpinAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  bool Trigger() override;
  bool IsAttacking() const override { return m_isSpinning; }
  sf::Time GetDuration() const override { return m_duration; }
  sf::Angle GetStartAngle() const override { return m_startAngle; }
  sf::Angle GetSweptArc() const override;
  Damage *GetDamage() override { return m_damage.get(); }

  void SetSensor(Handle<TargetSensorComponent> sensor);
  void SetOrbit(Handle<OrbitComponent> orbit);

  void SetCooldown(sf::Time cooldown) override;
  sf::Time GetCooldown() const override { return m_cooldown; }

  void SetDuration(sf::Time duration);

  void SetTurnCount(int turnCount);
  int GetTurnCount() const { return m_turnCount; }

private:
  void Finish();
  void HitSweptTargets();
  bool HasHit(Handle<Entity> entity) const;

  Handle<TargetSensorComponent> m_sensor;
  Handle<OrbitComponent> m_orbit;
  std::unique_ptr<Damage> m_damage;
  sf::Time m_cooldown = sf::seconds(2.f);
  sf::Time m_duration = sf::seconds(0.4f);
  int m_turnCount = 2;
  bool m_isSpinning = false;
  sf::Time m_spinElapsed = sf::Time::Zero;
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  sf::Angle m_startAngle = sf::Angle::Zero;
  Handle<Entity> m_hitTargets[TargetSensorComponent::MaxTargets]{};
  int m_hitTargetCount = 0;
  int m_damagedCount = 0;
};
} // namespace zorynth

#endif // __SPIN_ATTACK_COMPONENT
