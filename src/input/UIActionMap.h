#ifndef __UI_ACTION_MAP
#define __UI_ACTION_MAP

#include "input/Action.h"
#include "input/ActionMap.h"
#include "input/PointerAction.h"
#include "input/WheelAction.h"
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Window.hpp>

namespace zorynth::action {
class UI final : public ActionMap {
public:
  UI() {
    using Scan = sf::Keyboard::Scan;
    Navigate.Bind(Key(Scan::W), Key(Scan::S), Key(Scan::A), Key(Scan::D));
    Navigate.Bind(Key(Scan::Up), Key(Scan::Down), Key(Scan::Left),
                  Key(Scan::Right));
    Submit.Bind(Key(Scan::Enter));
    Submit.Bind(Key(Scan::Space));
    Cancel.Bind(Key(Scan::Escape));
    Click.Bind(Mouse(sf::Mouse::Button::Left));
    ContextClick.Bind(Mouse(sf::Mouse::Button::Right));
    Save.Bind(Control(Scan::S));
    Copy.Bind(Control(Scan::C));
    Cut.Bind(Control(Scan::X));
    Paste.Bind(Control(Scan::V));
    Undo.Bind(Control(Scan::Z));
    Redo.Bind(ControlShift(Scan::Z));
    Disable();
  }

  void Update(const sf::Window &window, const ActionMap *blockingMap) override {
    const bool focused = window.hasFocus();
    Navigate.Update(focused, m_enabled, blockingMap);
    Submit.Update(focused, m_enabled, blockingMap);
    Cancel.Update(focused, m_enabled, blockingMap);
    Click.Update(focused, m_enabled, blockingMap);
    ContextClick.Update(focused, m_enabled, blockingMap);
    Save.Update(focused, m_enabled, blockingMap);
    Copy.Update(focused, m_enabled, blockingMap);
    Cut.Update(focused, m_enabled, blockingMap);
    Paste.Update(focused, m_enabled, blockingMap);
    Undo.Update(focused, m_enabled, blockingMap);
    Redo.Update(focused, m_enabled, blockingMap);
    Pointer.Update(window, m_enabled);
    Wheel.Update(m_enabled && focused);
    HorizontalWheel.Update(m_enabled && focused);
  }

  void HandleEvent(const sf::Event &event) {
    Wheel.HandleEvent(event);
    HorizontalWheel.HandleEvent(event);
  }

  bool IsBoundTo(const Input &input) const override {
    return Navigate.IsBoundTo(input) || Submit.IsBoundTo(input) ||
           Cancel.IsBoundTo(input) || Click.IsBoundTo(input) ||
           ContextClick.IsBoundTo(input) || Save.IsBoundTo(input) ||
           Copy.IsBoundTo(input) || Cut.IsBoundTo(input) ||
           Paste.IsBoundTo(input) || Undo.IsBoundTo(input) ||
           Redo.IsBoundTo(input);
  }

  Action<sf::Vector2f> Navigate;
  Action<bool> Submit;
  Action<bool> Cancel;
  Action<bool> Click;
  Action<bool> ContextClick;
  Action<bool> Save;
  Action<bool> Copy;
  Action<bool> Cut;
  Action<bool> Paste;
  Action<bool> Undo;
  Action<bool> Redo;
  PointerAction Pointer;
  WheelAction Wheel{sf::Mouse::Wheel::Vertical};
  WheelAction HorizontalWheel{sf::Mouse::Wheel::Horizontal};
};
} // namespace zorynth::action

#endif // __UI_ACTION_MAP
