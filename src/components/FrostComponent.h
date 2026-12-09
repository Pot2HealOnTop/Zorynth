#ifndef __FROST_COMPONENT
#define __FROST_COMPONENT

#include "components/StatsComponent.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class HitFlashComponent;
class SpriteComponent;

class FrostComponent : public Component {
public:
  explicit FrostComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Start();
  bool IsActive() const { return m_remaining > sf::Time::Zero; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

  void SetSpeedMultiplier(float speedMultiplier);
  float GetSpeedMultiplier() const { return m_speedMultiplier; }

  void SetTint(sf::Color tint) { m_tint = tint; }
  sf::Color GetTint() const { return m_tint; }

private:
  void SlowDown();
  void Tint();
  void Stop();
  void SetRestColor(sf::Color color);
  sf::Color FindRestColor() const;

  Handle<StatsComponent> m_stats;
  Handle<SpriteComponent> m_sprite;
  Handle<HitFlashComponent> m_hitFlash;
  sf::Time m_duration = sf::seconds(1.5f);
  float m_speedMultiplier = 0.5f;
  sf::Color m_tint{170, 220, 255};
  sf::Color m_previousColor = sf::Color::White;
  int m_modifier = StatsComponent::NoModifier;
  sf::Time m_remaining = sf::Time::Zero;
};
} // namespace zorynth

#endif // __FROST_COMPONENT
