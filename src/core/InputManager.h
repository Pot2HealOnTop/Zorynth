#ifndef __INPUT_MANAGER
#define __INPUT_MANAGER

#include "assets/DefaultCharacterActionMap.h"

namespace sf {
class Window;
}

namespace zorynth {
class InputManager {
public:
  InputManager() = default;
  InputManager(const InputManager &) = delete;
  InputManager(InputManager &&) = delete;
  InputManager &operator=(const InputManager &) = delete;
  InputManager &operator=(InputManager &&) = delete;
  ~InputManager() = default;

  void Update(const sf::Window &window);

  action::Default &GetActionMap() { return m_actionMap; }
  const action::Default &GetActionMap() const { return m_actionMap; }

private:
  action::Default m_actionMap;
};
} // namespace zorynth

#endif // __INPUT_MANAGER
