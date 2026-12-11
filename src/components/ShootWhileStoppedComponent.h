#ifndef __SHOOT_WHILE_STOPPED_COMPONENT
#define __SHOOT_WHILE_STOPPED_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "shooting/ShotPattern.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <memory>

namespace zorynth {
class MovementComponent;
class RandomGenerator;
class ProjectileComponent;
class Transform;

class ShootWhileStoppedComponent : public Component {
public:
  static constexpr int NoSpecialShot = -1;

  explicit ShootWhileStoppedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;
#ifdef ZORYNTH_DEBUG
  void DrawDebug(sf::RenderTarget &target) const override;
#endif

  void SetTransform(Handle<Transform> transform);
  void SetMovement(Handle<MovementComponent> movement);
  void SetTarget(Handle<const Transform> target) { m_target = target; }
  Handle<const Transform> GetTarget() const { return m_target; }

  void SetRange(float range);
  float GetRange() const { return m_range; }
  void SetCooldown(sf::Time cooldown);
  sf::Time GetCooldown() const { return m_cooldown; }
  void SetStopDuration(sf::Time stopDuration);
  sf::Time GetStopDuration() const { return m_stopDuration; }
  bool IsStopped() const { return m_isStopped; }
  void SetSpecialEvery(int specialEvery);
  int GetSpecialEvery() const { return m_specialEvery; }
  int GetLaunchedCount() const { return m_launchedCount; }

private:
  bool IsTargetInRange() const;
  bool HasOrderedShotTimes() const;
  void StartStop(RandomGenerator &random);
  int PickSpecialShot(RandomGenerator &random);
  void UpdateStop(sf::Time elapsed);
  void EndStop();
  void FireDueShots();
  void Launch(sf::Angle aim, const AssetHandle<EntityAsset> &entity);
  void ApplyDamageStat(ProjectileComponent &projectile);

  Handle<Transform> m_transform;
  Handle<MovementComponent> m_movement;
  Handle<const Transform> m_target;
  std::unique_ptr<ShotPattern> m_pattern;
  AssetHandle<EntityAsset> m_projectile;
  AssetHandle<EntityAsset> m_specialProjectile;
  int m_specialEvery = 0;
  int m_stopCount = 0;
  int m_specialShot = NoSpecialShot;
  float m_range = 400.f;
  sf::Time m_cooldown = sf::seconds(3.f);
  sf::Time m_stopDuration = sf::seconds(1.f);
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  sf::Time m_stopElapsed = sf::Time::Zero;
  sf::Angle m_aim = sf::Angle::Zero;
  int m_firedCount = 0;
  int m_launchedCount = 0;
  bool m_isStopped = false;
};
} // namespace zorynth

#endif // __SHOOT_WHILE_STOPPED_COMPONENT
