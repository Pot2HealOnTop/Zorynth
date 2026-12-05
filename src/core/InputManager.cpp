#include "core/InputManager.h"
#include <SFML/Window/Window.hpp>

void zorynth::InputManager::Update(const sf::Window &window) {
  m_uiActionMap.Update(window.hasFocus(), nullptr);
  m_actionMap.Update(window.hasFocus(), &m_uiActionMap);
}
