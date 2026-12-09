#ifndef __LINE_SHOT_PATTERN
#define __LINE_SHOT_PATTERN

#include "shooting/ShotPattern.h"

namespace zorynth {
class LineShotPattern : public ShotPattern {
public:
  void Describe(FieldVisitor &visitor) override;
  int GetShotCount() const override { return m_count; }
  sf::Time ComputeShotTime(int shotIndex) const override;
  sf::Angle ComputeShotAngle(int shotIndex) const override;

  void SetCount(int count);
  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }

private:
  int m_count = 3;
  sf::Time m_interval = sf::seconds(0.15f);
};
} // namespace zorynth

#endif // __LINE_SHOT_PATTERN
