#ifndef __PROJECTILE_ATTACK_COMPONENT
#define __PROJECTILE_ATTACK_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "components/AttackComponent.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class TargetSensorComponent;

class ProjectileAttackComponent : public AttackComponent {
public:
  explicit ProjectileAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  bool Trigger() override;
  bool IsAttacking() const override { return false; }
  sf::Time GetDuration() const override { return sf::Time::Zero; }
  sf::Angle GetStartAngle() const override { return m_aim; }
  sf::Angle GetSweptArc() const override { return sf::Angle::Zero; }
  Damage *GetDamage() override { return nullptr; }

  void SetSensor(Handle<TargetSensorComponent> sensor);
  void SetCooldown(sf::Time cooldown) override;
  sf::Time GetCooldown() const override { return m_cooldown; }

private:
  void Launch(sf::Vector2f from, sf::Angle aim);

  Handle<TargetSensorComponent> m_sensor;
  AssetHandle<EntityAsset> m_projectile;
  sf::Time m_cooldown = sf::seconds(1.f);
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  sf::Angle m_aim = sf::Angle::Zero;
};
} // namespace zorynth

#endif // __PROJECTILE_ATTACK_COMPONENT
