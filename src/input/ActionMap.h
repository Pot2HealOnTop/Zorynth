#ifndef __ACTION_MAP
#define __ACTION_MAP

namespace zorynth::action {
class ActionMap {
public:
  virtual ~ActionMap() = default;

  void Enable() { m_enabled = true; }
  void Disable() { m_enabled = false; }
  bool IsEnabled() const { return m_enabled; }

  virtual void Update(bool focused) = 0;

protected:
  bool m_enabled = true;
};
} // namespace zorynth::action

#endif // __ACTION_MAP
