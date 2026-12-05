#ifndef __INPUT_MANAGER
#define __INPUT_MANAGER

#include "input/DefaultCharacterActionMap.h"
#include "input/UIActionMap.h"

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
  action::UI &GetUIActionMap() { return m_uiActionMap; }
  const action::UI &GetUIActionMap() const { return m_uiActionMap; }

private:
  action::UI m_uiActionMap;
  action::Default m_actionMap;
};
} // namespace zorynth

#endif // __INPUT_MANAGER
