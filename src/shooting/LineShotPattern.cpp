#include "shooting/LineShotPattern.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_POLYMORPHIC(ShotPattern, LineShotPattern);

void zorynth::LineShotPattern::Describe(FieldVisitor &visitor) {
  int count = m_count;
  visitor.Field("count", count);
  SetCount(count);
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
}

sf::Time zorynth::LineShotPattern::ComputeShotTime(int shotIndex) const {
  return m_interval * static_cast<float>(shotIndex);
}

sf::Angle zorynth::LineShotPattern::ComputeShotAngle(int) const {
  return sf::Angle::Zero;
}

void zorynth::LineShotPattern::SetCount(int count) {
  if (count <= 0) {
    Fatal("LineShotPattern::SetCount: count must be positive");
  }
  m_count = count;
}

void zorynth::LineShotPattern::SetInterval(sf::Time interval) {
  if (interval < sf::Time::Zero) {
    Fatal("LineShotPattern::SetInterval: negative interval");
  }
  m_interval = interval;
}
