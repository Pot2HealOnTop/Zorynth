#ifndef __DAMAGE
#define __DAMAGE

#include "components/HealthComponent.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class FieldVisitor;

class Damage {
public:
  Damage();
  virtual ~Damage();

  virtual bool Apply(Handle<HealthComponent> health,
                     sf::Vector2f direction) = 0;
  virtual void Describe(FieldVisitor &visitor) = 0;
  virtual float GetAmount() const = 0;
  virtual void SetAmount(float amount) = 0;
};
} // namespace zorynth

#endif // __DAMAGE
