#ifndef __INPUT
#define __INPUT

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <memory>

namespace zorynth::action {
class Input {
public:
  virtual ~Input() = default;

  void Update() {
    m_wasPressed = m_isPressed;
    m_isPressed = ReadState();
  }

  bool IsPressed() const { return m_isPressed; }
  bool IsPressedThisFrame() const { return m_isPressed && !m_wasPressed; }
  bool IsReleasedThisFrame() const { return !m_isPressed && m_wasPressed; }

protected:
  virtual bool ReadState() const = 0;

private:
  bool m_isPressed = false;
  bool m_wasPressed = false;
};

class KeyInput final : public Input {
public:
  explicit KeyInput(sf::Keyboard::Scancode scancode) : m_scancode(scancode) {}

protected:
  bool ReadState() const override {
    return sf::Keyboard::isKeyPressed(m_scancode);
  }

private:
  sf::Keyboard::Scancode m_scancode;
};

class MouseInput final : public Input {
public:
  explicit MouseInput(sf::Mouse::Button button) : m_button(button) {}

protected:
  bool ReadState() const override {
    return sf::Mouse::isButtonPressed(m_button);
  }

private:
  sf::Mouse::Button m_button;
};

inline std::unique_ptr<Input> Key(sf::Keyboard::Scancode scancode) {
  return std::make_unique<KeyInput>(scancode);
}

inline std::unique_ptr<Input> Mouse(sf::Mouse::Button button) {
  return std::make_unique<MouseInput>(button);
}
} // namespace zorynth::action

#endif // __INPUT
