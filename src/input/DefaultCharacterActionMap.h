#ifndef __DEFAULT_CHARACTER_ACTION_MAP
#define __DEFAULT_CHARACTER_ACTION_MAP

#include "input/Action.h"
#include "input/ActionMap.h"
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Window.hpp>

namespace zorynth::action {
class Default final : public ActionMap {
public:
  Default() {
    using Scan = sf::Keyboard::Scan;
    Movement.BlockableByUI = true;
    Movement.Bind(Key(Scan::W), Key(Scan::S), Key(Scan::A), Key(Scan::D));
    Movement.Bind(Key(Scan::Up), Key(Scan::Down), Key(Scan::Left),
                  Key(Scan::Right));
    ToggleDebugPhysics.Bind(Key(Scan::F1));
    DebugSwapPalette.Bind(Key(Scan::F2));
    ToggleUIDemo.Bind(Key(Scan::F3));
  }

  void Update(const sf::Window &window, const ActionMap *blockingMap) override {
    const bool focused = window.hasFocus();
    Movement.Update(focused, m_enabled, blockingMap);
    ToggleDebugPhysics.Update(focused, m_enabled, blockingMap);
    DebugSwapPalette.Update(focused, m_enabled, blockingMap);
    ToggleUIDemo.Update(focused, m_enabled, blockingMap);
  }

  bool IsBoundTo(const Input &input) const override {
    return Movement.IsBoundTo(input) || ToggleDebugPhysics.IsBoundTo(input) ||
           DebugSwapPalette.IsBoundTo(input) || ToggleUIDemo.IsBoundTo(input);
  }

  Action<sf::Vector2f> Movement;
  Action<bool> ToggleDebugPhysics;
  Action<bool> DebugSwapPalette;
  Action<bool> ToggleUIDemo;
};
} // namespace zorynth::action

#endif // __DEFAULT_CHARACTER_ACTION_MAP
