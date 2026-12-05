#ifndef __DEFAULT_CHARACTER_ACTION_MAP
#define __DEFAULT_CHARACTER_ACTION_MAP

#include "assets/Action.h"
#include "assets/ActionMap.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth::action {
class Default final : public ActionMap {
public:
  Default() {
    using Scan = sf::Keyboard::Scan;
    Movement.Bind(Key(Scan::W), Key(Scan::S), Key(Scan::A), Key(Scan::D));
    Movement.Bind(Key(Scan::Up), Key(Scan::Down), Key(Scan::Left),
                  Key(Scan::Right));
    ToggleDebugPhysics.Bind(Key(Scan::F1));
    DebugSwapPalette.Bind(Key(Scan::F2));
  }

  void Update(bool focused) override {
    Movement.Update(focused, m_enabled);
    ToggleDebugPhysics.Update(focused, m_enabled);
    DebugSwapPalette.Update(focused, m_enabled);
  }

  Action<sf::Vector2f> Movement;
  Action<bool> ToggleDebugPhysics;
  Action<bool> DebugSwapPalette;
};
} // namespace zorynth::action

#endif // __DEFAULT_CHARACTER_ACTION_MAP
