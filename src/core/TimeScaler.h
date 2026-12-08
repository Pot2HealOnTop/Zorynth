#ifndef __TIME_SCALER
#define __TIME_SCALER

#include <SFML/System/Time.hpp>

namespace zorynth {
class TimeScaler {
public:
  void RequestSlowMotion(float scale, sf::Time duration);
  sf::Time Scale(sf::Time realElapsed);

  bool IsSlowed() const { return m_remaining > sf::Time::Zero; }
  float GetScale() const { return IsSlowed() ? m_scale : 1.f; }
  sf::Time GetRealElapsed() const { return m_realElapsed; }

private:
  float m_scale = 1.f;
  sf::Time m_remaining = sf::Time::Zero;
  sf::Time m_realElapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __TIME_SCALER
