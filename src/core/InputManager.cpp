#include "core/InputManager.h"
#include <SFML/Window/Window.hpp>

void zorynth::InputManager::HandleEvent(const sf::Event &event) {
  m_textInput.HandleEvent(event);
  m_uiActionMap.HandleEvent(event);
}

void zorynth::InputManager::Update(const sf::Window &window) {
  m_textInput.Update();
  m_uiActionMap.Update(window, nullptr);
  m_actionMap.Update(window, &m_uiActionMap);
#ifdef ZORYNTH_DEBUG
  m_debugActionMap.Update(window, nullptr);
#endif
}
