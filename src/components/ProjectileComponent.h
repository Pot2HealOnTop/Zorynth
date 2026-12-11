#ifndef __PROJECTILE_COMPONENT
#define __PROJECTILE_COMPONENT

#include "abilities/Damage.h"
#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <memory>

namespace zorynth {
class PhysicsManager;
class Transform;

class ProjectileComponent : public Component {
public:
  static constexpr int MaxHits = 16;

  explicit ProjectileComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Launch(sf::Vector2f from, sf::Angle direction);
  void Redirect(sf::Angle direction);

  void SetTransform(Handle<Transform> transform);
  void SetSpeed(float speed);
  float GetSpeed() const { return m_speed; }
  void SetDistance(float distance);
  float GetDistance() const { return m_distance; }
  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }
  void SetPierce(int pierce);
  int GetPierce() const { return m_pierce; }
  void SetTargetChannels(std::uint32_t channelMask) {
    m_channelMask = channelMask;
  }
  std::uint32_t GetTargetChannels() const { return m_channelMask; }
  Damage *GetDamage() { return m_damage.get(); }
  void SetSpawnOnEnd(const AssetHandle<EntityAsset> &entity) {
    m_spawnOnEnd = entity;
  }
  const AssetHandle<EntityAsset> &GetSpawnOnEnd() const { return m_spawnOnEnd; }
  sf::Vector2f GetDirection() const { return m_direction; }

private:
  bool HitOverlappingTargets();
  bool HasHit(Handle<Entity> entity) const;
  void End();
  void SpawnAtEnd();

  Handle<Transform> m_transform;
  std::unique_ptr<Damage> m_damage;
  std::uint32_t m_channelMask = 0;
  float m_speed = 500.f;
  float m_distance = 400.f;
  float m_radius = 12.f;
  int m_pierce = 0;
  AssetHandle<EntityAsset> m_spawnOnEnd;
  float m_travelled = 0.f;
  sf::Vector2f m_direction{1.f, 0.f};
  Handle<Entity> m_hits[MaxHits]{};
  int m_hitCount = 0;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __PROJECTILE_COMPONENT
