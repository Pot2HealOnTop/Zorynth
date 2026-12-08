#include "core/TimeScaler.h"
#include "core/Fatal.h"

void zorynth::TimeScaler::RequestSlowMotion(float scale, sf::Time duration) {
  if (scale < 0.f || scale > 1.f) {
    Fatal("TimeScaler::RequestSlowMotion: scale must be in [0, 1]");
  }
  if (!IsSlowed() || scale < m_scale) {
    m_scale = scale;
  }
  if (duration > m_remaining) {
    m_remaining = duration;
  }
}

sf::Time zorynth::TimeScaler::Scale(sf::Time realElapsed) {
  m_realElapsed = realElapsed;
  const float scale = GetScale();
  if (IsSlowed()) {
    m_remaining -= realElapsed;
  }
  return realElapsed * scale;
}
