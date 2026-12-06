#ifndef __ACTION_MAP
#define __ACTION_MAP

namespace sf {
class Window;
}

namespace zorynth::action {
class Input;

class ActionMap {
public:
  virtual ~ActionMap() = default;

  void Enable() { m_enabled = true; }
  void Disable() { m_enabled = false; }
  bool IsEnabled() const { return m_enabled; }

  virtual void Update(const sf::Window &window,
                      const ActionMap *blockingMap) = 0;
  virtual bool IsBoundTo(const Input &input) const = 0;

protected:
  bool m_enabled = true;
};
} // namespace zorynth::action

#endif // __ACTION_MAP
