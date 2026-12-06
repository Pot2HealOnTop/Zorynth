#ifndef __POINTER_ACTION
#define __POINTER_ACTION

#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Window.hpp>

namespace zorynth::action {
class PointerAction {
public:
  bool WorkUnfocused = false;

  void Update(const sf::Window &window, bool enabled) {
    m_previous = m_value;
    if (enabled && (window.hasFocus() || WorkUnfocused)) {
      m_value = sf::Mouse::getPosition(window);
    }
  }

  sf::Vector2i GetValue() const { return m_value; }
  bool HasMovedThisFrame() const { return m_value != m_previous; }

private:
  sf::Vector2i m_value{};
  sf::Vector2i m_previous{};
};
} // namespace zorynth::action

#endif // __POINTER_ACTION
