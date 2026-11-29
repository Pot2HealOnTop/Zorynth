#ifndef __INPUT_MANAGER
#define __INPUT_MANAGER

#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>

namespace zorynth {
class InputManager {
public:
  InputManager() = default;
  InputManager(const InputManager &) = delete;
  InputManager(InputManager &&) = delete;
  InputManager &operator=(const InputManager &) = delete;
  InputManager &operator=(InputManager &&) = delete;
  ~InputManager() = default;

  void HandleEvent(const sf::Event &event);
  sf::Vector2f GetMovement() const;

private:
  void SetKeyState(sf::Keyboard::Key key, bool isPressed);

  bool m_forward = false;
  bool m_backward = false;
  bool m_left = false;
  bool m_right = false;
};
} // namespace zorynth

#endif // __INPUT_MANAGER
