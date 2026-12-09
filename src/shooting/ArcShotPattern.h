#ifndef __ARC_SHOT_PATTERN
#define __ARC_SHOT_PATTERN

#include "shooting/ShotPattern.h"

namespace zorynth {
class ArcShotPattern : public ShotPattern {
public:
  void Describe(FieldVisitor &visitor) override;
  int GetShotCount() const override { return m_count; }
  sf::Time ComputeShotTime(int shotIndex) const override;
  sf::Angle ComputeShotAngle(int shotIndex) const override;

  void SetCount(int count);
  void SetArc(sf::Angle arc);
  sf::Angle GetArc() const { return m_arc; }

private:
  int m_count = 5;
  sf::Angle m_arc = sf::degrees(60.f);
};
} // namespace zorynth

#endif // __ARC_SHOT_PATTERN
