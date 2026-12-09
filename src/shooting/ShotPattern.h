#ifndef __SHOT_PATTERN
#define __SHOT_PATTERN

#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class FieldVisitor;

class ShotPattern {
public:
  ShotPattern();
  virtual ~ShotPattern();

  virtual void Describe(FieldVisitor &visitor) = 0;
  virtual int GetShotCount() const = 0;
  virtual sf::Time ComputeShotTime(int shotIndex) const = 0;
  virtual sf::Angle ComputeShotAngle(int shotIndex) const = 0;

  sf::Time ComputeDuration() const;
};
} // namespace zorynth

#endif // __SHOT_PATTERN
