#include "editor/EditorHistory.h"
#include <utility>

void zorynth::EditorHistory::Reset(const std::string &text) {
  m_states[0] = text;
  m_count = 1;
  m_current = 0;
}

void zorynth::EditorHistory::Record(const std::string &text) {
  if (m_current < 0) {
    Reset(text);
    return;
  }
  if (m_states[m_current] == text) {
    return;
  }
  m_count = m_current + 1;
  if (m_count == MaxStates) {
    DropOldestState();
  }
  m_states[m_count] = text;
  m_current = m_count;
  m_count++;
}

bool zorynth::EditorHistory::Undo(std::string &text) {
  if (!CanUndo()) {
    return false;
  }
  m_current--;
  text = m_states[m_current];
  return true;
}

bool zorynth::EditorHistory::Redo(std::string &text) {
  if (!CanRedo()) {
    return false;
  }
  m_current++;
  text = m_states[m_current];
  return true;
}

void zorynth::EditorHistory::DropOldestState() {
  for (int index = 1; index < m_count; index++) {
    m_states[index - 1] = std::move(m_states[index]);
  }
  m_count--;
  m_current--;
}
