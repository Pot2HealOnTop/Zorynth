#include "shooting/ArcShotPattern.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_POLYMORPHIC(ShotPattern, ArcShotPattern);

void zorynth::ArcShotPattern::Describe(FieldVisitor &visitor) {
  int count = m_count;
  visitor.Field("count", count);
  SetCount(count);
  sf::Angle arc = m_arc;
  visitor.Field("arc", arc);
  SetArc(arc);
}

sf::Time zorynth::ArcShotPattern::ComputeShotTime(int) const {
  return sf::Time::Zero;
}

sf::Angle zorynth::ArcShotPattern::ComputeShotAngle(int shotIndex) const {
  if (m_count == 1) {
    return sf::Angle::Zero;
  }
  const float progress =
      static_cast<float>(shotIndex) / static_cast<float>(m_count - 1);
  return m_arc * (progress - 0.5f);
}

void zorynth::ArcShotPattern::SetCount(int count) {
  if (count <= 0) {
    Fatal("ArcShotPattern::SetCount: count must be positive");
  }
  m_count = count;
}

void zorynth::ArcShotPattern::SetArc(sf::Angle arc) {
  if (arc < sf::Angle::Zero) {
    Fatal("ArcShotPattern::SetArc: negative arc");
  }
  m_arc = arc;
}
