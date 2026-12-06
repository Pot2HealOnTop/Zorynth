#ifndef __DEBUG_ACTION_MAP
#define __DEBUG_ACTION_MAP

#include "input/Action.h"
#include "input/ActionMap.h"
#include <SFML/Window/Window.hpp>

namespace zorynth::action {
class Debug final : public ActionMap {
public:
  Debug() {
    using Scan = sf::Keyboard::Scan;
    ToggleDebugPhysics.Bind(Key(Scan::F1));
    SwapPalette.Bind(Key(Scan::F2));
    ToggleUIDemo.Bind(Key(Scan::F3));
  }

  void Update(const sf::Window &window, const ActionMap *blockingMap) override {
    const bool focused = window.hasFocus();
    ToggleDebugPhysics.Update(focused, m_enabled, blockingMap);
    SwapPalette.Update(focused, m_enabled, blockingMap);
    ToggleUIDemo.Update(focused, m_enabled, blockingMap);
  }

  bool IsBoundTo(const Input &input) const override {
    return ToggleDebugPhysics.IsBoundTo(input) ||
           SwapPalette.IsBoundTo(input) || ToggleUIDemo.IsBoundTo(input);
  }

  Action<bool> ToggleDebugPhysics;
  Action<bool> SwapPalette;
  Action<bool> ToggleUIDemo;
};
} // namespace zorynth::action

#endif // __DEBUG_ACTION_MAP
