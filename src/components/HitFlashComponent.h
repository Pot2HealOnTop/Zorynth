#ifndef __HIT_FLASH_COMPONENT
#define __HIT_FLASH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class SpriteComponent;

class HitFlashComponent : public Component, public IHealthListener {
public:
  explicit HitFlashComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetSprite(Handle<SpriteComponent> sprite);
  Handle<SpriteComponent> GetSprite() { return m_sprite; }
  Handle<const SpriteComponent> GetSprite() const { return m_sprite; }

  void SetColor(sf::Color color) { m_color = color; }
  sf::Color GetColor() const { return m_color; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

  void SetRestColor(sf::Color restColor);
  sf::Color GetRestColor() const { return m_restColor; }

  bool IsFlashing() const { return m_remaining > sf::Time::Zero; }

private:
  void RestoreColor();

  Handle<HealthComponent> m_health;
  Handle<SpriteComponent> m_sprite;
  sf::Color m_color = sf::Color::Red;
  sf::Time m_duration = sf::Time::Zero;
  sf::Time m_remaining = sf::Time::Zero;
  sf::Color m_restColor = sf::Color::White;
};
} // namespace zorynth

#endif // __HIT_FLASH_COMPONENT
