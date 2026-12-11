#ifndef __THRUST_ATTACK_COMPONENT
#define __THRUST_ATTACK_COMPONENT

#include "abilities/Damage.h"
#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "components/AttackComponent.h"
#include "core/Handle.h"
#include "core/PhysicsQuery.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <memory>

namespace zorynth {
class OrbitComponent;
class PhysicsManager;
class TargetSensorComponent;
class TimeScaler;
class Transform;

class ThrustAttackComponent : public AttackComponent {
public:
  static constexpr int MaxHits = 64;

  explicit ThrustAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  bool Trigger() override;
  bool IsAttacking() const override { return m_isThrusting; }
  sf::Time GetDuration() const override { return m_duration; }
  sf::Angle GetStartAngle() const override { return m_direction.angle(); }
  sf::Angle GetSweptArc() const override { return sf::Angle::Zero; }
  Damage *GetDamage() override { return m_damage.get(); }

  void SetTransform(Handle<Transform> transform);
  void SetSensor(Handle<TargetSensorComponent> sensor);
  void SetOrbit(Handle<OrbitComponent> orbit);
  void SetCooldown(sf::Time cooldown) override;
  sf::Time GetCooldown() const override { return m_cooldown; }
  void SetMaxCharges(int maxCharges);
  int GetMaxCharges() const { return m_maxCharges; }
  int GetCharges() const { return m_charges; }
  void SetDuration(sf::Time duration);
  void SetDistance(float distance);
  float GetDistance() const { return m_distance; }
  void SetWidth(float width);
  void SetPushRadius(float pushRadius);
  float GetPushRadius() const { return m_pushRadius; }
  void SetTrailSpacing(float trailSpacing);

private:
  Transform &GetWielder();
  void ProtectWielder();
  void PointOrbitAlongThrust();
  void ReleaseOrbit();
  void Finish();
  void Recharge(sf::Time elapsed);
  void HitTargetsAlong(float progress);
  void HitTargetsAround();
  int CollectHitsAlong(float reach, OverlapResult (&hits)[MaxHits]);
  int CollectHitsAround(OverlapResult (&hits)[MaxHits]);
  void HitNewTargets(const OverlapResult (&hits)[MaxHits], int count);
  bool HasHit(Handle<Entity> entity) const;
  void SpawnTrail();

  Handle<Transform> m_transform;
  Handle<TargetSensorComponent> m_sensor;
  Handle<OrbitComponent> m_orbit;
  std::unique_ptr<Damage> m_damage;
  AssetHandle<ParticleEffectAsset> m_trail;
  sf::Time m_cooldown = sf::seconds(1.f);
  sf::Time m_duration = sf::seconds(0.15f);
  float m_distance = 200.f;
  float m_width = 30.f;
  float m_pushRadius = 120.f;
  float m_trailSpacing = 24.f;
  bool m_isThrusting = false;
  sf::Time m_thrustElapsed = sf::Time::Zero;
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  int m_maxCharges = 1;
  int m_charges = 1;
  Handle<Entity> m_hitEntities[MaxHits]{};
  int m_hitEntityCount = 0;
  int m_damagedCount = 0;
  sf::Vector2f m_from{};
  sf::Vector2f m_direction{1.f, 0.f};
  TimeScaler *m_time = nullptr;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __THRUST_ATTACK_COMPONENT
