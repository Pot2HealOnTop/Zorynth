#include "core/InputManager.h"

void zorynth::InputManager::HandleEvent(const sf::Event &event) {
  if (const auto *keyPressed = event.getIf<sf::Event::KeyPressed>()) {
    SetKeyState(keyPressed->code, true);
  } else if (const auto *keyReleased = event.getIf<sf::Event::KeyReleased>()) {
    SetKeyState(keyReleased->code, false);
  } else if (event.is<sf::Event::FocusLost>()) {
    m_forward = false;
    m_backward = false;
    m_left = false;
    m_right = false;
  }
}

sf::Vector2f zorynth::InputManager::GetMovement() const {
  return {static_cast<float>(m_forward) - static_cast<float>(m_backward),
          static_cast<float>(m_right) - static_cast<float>(m_left)};
}

void zorynth::InputManager::SetKeyState(sf::Keyboard::Key key,
                                        bool isPressed) {
  switch (key) {
  case sf::Keyboard::Key::Z:
  case sf::Keyboard::Key::Up:
    m_forward = isPressed;
    break;
  case sf::Keyboard::Key::S:
  case sf::Keyboard::Key::Down: 
    m_backward = isPressed;
    break;
  case sf::Keyboard::Key::Q:
  case sf::Keyboard::Key::Left: 
    m_left = isPressed;
    break;
  case sf::Keyboard::Key::D:
  case sf::Keyboard::Key::Right:
    m_right = isPressed;
    break;
  default:
    break;
  }
}
