#ifndef __SLASH_COMPONENT
#define __SLASH_COMPONENT

#include "abilities/Damage.h"
#include "components/AttackComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <memory>
#include <utility>

namespace zorynth {
class OrbitComponent;
class SpriteComponent;

class SlashComponent : public AttackComponent {
public:
  explicit SlashComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<TargetSensorComponent> GetSensor() { return m_sensor; }
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetOrbit(Handle<OrbitComponent> orbit);
  Handle<OrbitComponent> GetOrbit() { return m_orbit; }
  Handle<const OrbitComponent> GetOrbit() const { return m_orbit; }

  void SetVisual(Handle<SpriteComponent> visual);
  Handle<SpriteComponent> GetVisual() { return m_visual; }
  Handle<const SpriteComponent> GetVisual() const { return m_visual; }

  void SetDamage(std::unique_ptr<Damage> damage) {
    m_damage = std::move(damage);
  }
  Damage *GetDamage() override { return m_damage.get(); }

  void SetCooldown(sf::Time cooldown);
  sf::Time GetCooldown() const { return m_cooldown; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const override { return m_duration; }

  void SetArcLimits(sf::Angle minArc, sf::Angle maxArc);
  sf::Angle GetMinArc() const { return m_minArc; }
  sf::Angle GetMaxArc() const { return m_maxArc; }

  void SetMargin(sf::Angle margin);
  sf::Angle GetMargin() const { return m_margin; }

  bool Trigger() override;
  bool IsAttacking() const override { return m_isSlashing; }
  sf::Angle GetStartAngle() const override { return m_startAngle; }
  sf::Angle GetArc() const { return m_arc; }
  sf::Angle GetSweptArc() const override;

  void SetComboLength(int comboLength);
  int GetComboLength() const { return m_comboLength; }
  bool IsFinisher() const { return m_isFinisher; }

private:
  sf::Time GetCurrentDuration() const;
  Damage *GetCurrentDamage();
  void Start(sf::Angle startAngle, sf::Angle arc);
  void Finish();
  void CollectTargetsInArc();
  void DamageCollectedTargets();
  void SetVisualVisible(bool isVisible);

  Handle<TargetSensorComponent> m_sensor;
  Handle<OrbitComponent> m_orbit;
  Handle<SpriteComponent> m_visual;
  std::unique_ptr<Damage> m_damage;
  std::unique_ptr<Damage> m_finisherDamage;
  int m_comboLength = 0;
  int m_comboCount = 0;
  bool m_isFinisher = false;
  sf::Time m_cooldown = sf::seconds(1.f);
  sf::Time m_duration = sf::seconds(0.2f);
  sf::Angle m_minArc = sf::degrees(90.f);
  sf::Angle m_maxArc = sf::degrees(180.f);
  sf::Angle m_margin = sf::degrees(20.f);
  sf::Angle m_arc = sf::Angle::Zero;
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  sf::Time m_slashElapsed = sf::Time::Zero;
  sf::Angle m_startAngle = sf::Angle::Zero;
  bool m_isSlashing = false;
  Handle<Entity> m_hitTargets[TargetSensorComponent::MaxTargets]{};
  sf::Vector2f m_hitDirections[TargetSensorComponent::MaxTargets]{};
  int m_hitTargetCount = 0;
};
} // namespace zorynth

#endif // __SLASH_COMPONENT
