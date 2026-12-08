#ifndef __ATTACK_COMPONENT
#define __ATTACK_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class Damage;

class AttackComponent : public Component {
public:
  explicit AttackComponent(Handle<Entity> owner) : Component(owner) {}

  void Describe(FieldVisitor &visitor) override;

  virtual bool Trigger() = 0;
  virtual bool IsAttacking() const = 0;
  virtual sf::Time GetDuration() const = 0;
  virtual sf::Angle GetStartAngle() const = 0;
  virtual sf::Angle GetSweptArc() const = 0;
  virtual Damage *GetDamage() = 0;

  void SetAutoTrigger(bool isAutoTrigger) { m_isAutoTrigger = isAutoTrigger; }
  bool IsAutoTrigger() const { return m_isAutoTrigger; }

private:
  bool m_isAutoTrigger = true;
};
} // namespace zorynth

#endif // __ATTACK_COMPONENT
