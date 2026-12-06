#ifndef __WHEEL_ACTION
#define __WHEEL_ACTION

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

namespace zorynth::action {
class WheelAction {
public:
  explicit WheelAction(sf::Mouse::Wheel wheel) : m_wheel(wheel) {}

  void HandleEvent(const sf::Event &event) {
    const auto *scrolled = event.getIf<sf::Event::MouseWheelScrolled>();
    if (scrolled != nullptr && GetScrolledWheel(*scrolled) == m_wheel) {
      m_pendingDelta += scrolled->delta;
    }
  }

  void Update(bool enabled) {
    m_value = enabled ? m_pendingDelta : 0.f;
    m_pendingDelta = 0.f;
  }

  float GetValue() const { return m_value; }

private:
  static sf::Mouse::Wheel
  GetScrolledWheel(const sf::Event::MouseWheelScrolled &scrolled) {
    if (scrolled.wheel == sf::Mouse::Wheel::Vertical && IsShiftPressed()) {
      return sf::Mouse::Wheel::Horizontal;
    }
    return scrolled.wheel;
  }

  static bool IsShiftPressed() {
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LShift) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::RShift);
  }

  sf::Mouse::Wheel m_wheel;
  float m_pendingDelta = 0.f;
  float m_value = 0.f;
};
} // namespace zorynth::action

#endif // __WHEEL_ACTION
