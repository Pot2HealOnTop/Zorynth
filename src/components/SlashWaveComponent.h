#ifndef __SLASH_WAVE_COMPONENT
#define __SLASH_WAVE_COMPONENT

#include "abilities/Damage.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <memory>

namespace zorynth {
class PhysicsManager;
class Transform;

class SlashWaveComponent : public Component {
public:
  static constexpr int MaxHits = 64;

  explicit SlashWaveComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Launch(sf::Vector2f from, sf::Angle direction);

  void SetTransform(Handle<Transform> transform);
  void SetSpeed(float speed);
  void SetDistance(float distance);
  void SetRadius(float radius);
  Damage *GetDamage() { return m_damage.get(); }
  sf::Vector2f GetDirection() const { return m_direction; }

private:
  void HitOverlappingTargets();
  bool HasHit(Handle<Entity> entity) const;
  void RememberHit(Handle<Entity> entity);

  Handle<Transform> m_transform;
  std::unique_ptr<Damage> m_damage;
  std::uint32_t m_channelMask = 0;
  float m_speed = 600.f;
  float m_distance = 300.f;
  float m_radius = 40.f;
  float m_travelled = 0.f;
  sf::Vector2f m_direction{1.f, 0.f};
  Handle<Entity> m_hits[MaxHits]{};
  int m_hitCount = 0;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __SLASH_WAVE_COMPONENT
