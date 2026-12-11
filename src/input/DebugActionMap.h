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
    ToggleInvincible.Bind(Key(Scan::F5));
    ToggleOneShot.Bind(Key(Scan::F6));
    LevelUp.Bind(Key(Scan::F7));
    FullHeal.Bind(Key(Scan::F8));
    SkipToBoss.Bind(Key(Scan::F9));
  }

  void Update(const sf::Window &window, const ActionMap *blockingMap) override {
    const bool focused = window.hasFocus();
    ToggleDebugPhysics.Update(focused, m_enabled, blockingMap);
    SwapPalette.Update(focused, m_enabled, blockingMap);
    ToggleUIDemo.Update(focused, m_enabled, blockingMap);
    ToggleInvincible.Update(focused, m_enabled, blockingMap);
    ToggleOneShot.Update(focused, m_enabled, blockingMap);
    LevelUp.Update(focused, m_enabled, blockingMap);
    FullHeal.Update(focused, m_enabled, blockingMap);
    SkipToBoss.Update(focused, m_enabled, blockingMap);
  }

  bool IsBoundTo(const Input &input) const override {
    return ToggleDebugPhysics.IsBoundTo(input) ||
           SwapPalette.IsBoundTo(input) || ToggleUIDemo.IsBoundTo(input) ||
           ToggleInvincible.IsBoundTo(input) ||
           ToggleOneShot.IsBoundTo(input) || LevelUp.IsBoundTo(input) ||
           FullHeal.IsBoundTo(input) || SkipToBoss.IsBoundTo(input);
  }

  Action<bool> ToggleDebugPhysics;
  Action<bool> SwapPalette;
  Action<bool> ToggleUIDemo;
  Action<bool> ToggleInvincible;
  Action<bool> ToggleOneShot;
  Action<bool> LevelUp;
  Action<bool> FullHeal;
  Action<bool> SkipToBoss;
};
} // namespace zorynth::action

#endif // __DEBUG_ACTION_MAP
