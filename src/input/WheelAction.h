#ifndef __WHEEL_ACTION
#define __WHEEL_ACTION

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>

namespace zorynth::action {
class WheelAction {
public:
  void HandleEvent(const sf::Event &event) {
    const auto *scrolled = event.getIf<sf::Event::MouseWheelScrolled>();
    if (scrolled != nullptr && scrolled->wheel == sf::Mouse::Wheel::Vertical) {
      m_pendingDelta += scrolled->delta;
    }
  }

  void Update(bool enabled) {
    m_value = enabled ? m_pendingDelta : 0.f;
    m_pendingDelta = 0.f;
  }

  float GetValue() const { return m_value; }

private:
  float m_pendingDelta = 0.f;
  float m_value = 0.f;
};
} // namespace zorynth::action

#endif // __WHEEL_ACTION
