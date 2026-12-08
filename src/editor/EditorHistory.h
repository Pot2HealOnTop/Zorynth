#ifndef __EDITOR_HISTORY
#define __EDITOR_HISTORY

#include <string>

namespace zorynth {
class EditorHistory {
public:
  static constexpr int MaxStates = 64;

  void Reset(const std::string &text);
  void Record(const std::string &text);
  bool Undo(std::string &text);
  bool Redo(std::string &text);

  bool CanUndo() const { return m_current > 0; }
  bool CanRedo() const { return m_current + 1 < m_count; }

private:
  void DropOldestState();

  std::string m_states[MaxStates];
  int m_count = 0;
  int m_current = -1;
};
} // namespace zorynth

#endif // __EDITOR_HISTORY
