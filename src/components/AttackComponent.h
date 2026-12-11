#ifndef __ATTACK_COMPONENT
#define __ATTACK_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class Damage;
class SpriteComponent;

class AttackComponent : public Component {
public:
  explicit AttackComponent(Handle<Entity> owner) : Component(owner) {}

  void Describe(FieldVisitor &visitor) override;

  virtual bool Trigger() = 0;
  virtual bool IsAttacking() const = 0;
  virtual sf::Time GetDuration() const = 0;
  virtual sf::Angle GetStartAngle() const = 0;
  virtual sf::Angle GetSweptArc() const = 0;
  virtual sf::Angle GetAimAngle() const { return GetStartAngle(); }
  virtual Damage *GetDamage() = 0;
  virtual Damage *GetFinisherDamage() { return nullptr; }
  virtual sf::Time GetCooldown() const = 0;
  virtual void SetCooldown(sf::Time cooldown) = 0;

  void SetAutoTrigger(bool isAutoTrigger) { m_isAutoTrigger = isAutoTrigger; }
  bool IsAutoTrigger() const { return m_isAutoTrigger; }

  void SetVisual(Handle<SpriteComponent> visual);
  Handle<SpriteComponent> GetVisual() { return m_visual; }
  Handle<const SpriteComponent> GetVisual() const { return m_visual; }

  int GetLastHitCount() const { return m_lastHitCount; }
  int GetStartedCount() const { return m_startedCount; }

protected:
  void SetVisualVisible(bool isVisible);
  void SetLastHitCount(int hitCount) { m_lastHitCount = hitCount; }
  void NotifyStarted() { m_startedCount++; }

private:
  bool m_isAutoTrigger = true;
  int m_lastHitCount = 0;
  int m_startedCount = 0;
  Handle<SpriteComponent> m_visual;
};
} // namespace zorynth

#endif // __ATTACK_COMPONENT
