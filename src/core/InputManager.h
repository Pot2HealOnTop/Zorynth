#ifndef __INPUT_MANAGER
#define __INPUT_MANAGER

#include "input/DefaultCharacterActionMap.h"
#ifdef ZORYNTH_DEBUG
#include "input/DebugActionMap.h"
#endif
#include "input/TextInput.h"
#include "input/UIActionMap.h"

namespace sf {
class Event;
class Window;
} // namespace sf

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
  void Update(const sf::Window &window);

  action::Default &GetActionMap() { return m_actionMap; }
  const action::Default &GetActionMap() const { return m_actionMap; }
  action::UI &GetUIActionMap() { return m_uiActionMap; }
  const action::UI &GetUIActionMap() const { return m_uiActionMap; }
  const TextInput &GetTextInput() const { return m_textInput; }
#ifdef ZORYNTH_DEBUG
  action::Debug &GetDebugActionMap() { return m_debugActionMap; }
  const action::Debug &GetDebugActionMap() const { return m_debugActionMap; }
#endif

private:
  TextInput m_textInput;
  action::UI m_uiActionMap;
  action::Default m_actionMap;
#ifdef ZORYNTH_DEBUG
  action::Debug m_debugActionMap;
#endif
};
} // namespace zorynth

#endif // __INPUT_MANAGER
