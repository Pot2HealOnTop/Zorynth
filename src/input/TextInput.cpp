#include "input/TextInput.h"
#include "core/Fatal.h"
#include <SFML/Window/Event.hpp>

namespace {
constexpr char32_t FirstPrintableCharacter = U' ';
constexpr char32_t DeleteCharacter = 0x7F;

bool IsPrintable(char32_t character) {
  return character >= FirstPrintableCharacter && character != DeleteCharacter;
}

bool FindEditKey(sf::Keyboard::Scan scan, zorynth::TextEditKey &key) {
  using Scan = sf::Keyboard::Scan;
  switch (scan) {
  case Scan::Left:
    key = zorynth::TextEditKey::Left;
    return true;
  case Scan::Right:
    key = zorynth::TextEditKey::Right;
    return true;
  case Scan::Home:
    key = zorynth::TextEditKey::Home;
    return true;
  case Scan::End:
    key = zorynth::TextEditKey::End;
    return true;
  case Scan::Backspace:
    key = zorynth::TextEditKey::Backspace;
    return true;
  case Scan::Delete:
    key = zorynth::TextEditKey::Delete;
    return true;
  case Scan::Enter:
  case Scan::NumpadEnter:
    key = zorynth::TextEditKey::Enter;
    return true;
  default:
    return false;
  }
}
} // namespace

void zorynth::TextInput::HandleEvent(const sf::Event &event) {
  if (const auto *text = event.getIf<sf::Event::TextEntered>()) {
    if (IsPrintable(text->unicode)) {
      AddCharacter(text->unicode);
    }
    return;
  }
  if (const auto *key = event.getIf<sf::Event::KeyPressed>()) {
    TextEditKey editKey{};
    if (FindEditKey(key->scancode, editKey)) {
      AddEditKey(editKey);
    }
  }
}

void zorynth::TextInput::Update() {
  for (int index = 0; index < m_pendingCharacterCount; index++) {
    m_characters[index] = m_pendingCharacters[index];
  }
  m_characterCount = m_pendingCharacterCount;
  m_pendingCharacterCount = 0;
  for (int index = 0; index < m_pendingEditKeyCount; index++) {
    m_editKeys[index] = m_pendingEditKeys[index];
  }
  m_editKeyCount = m_pendingEditKeyCount;
  m_pendingEditKeyCount = 0;
}

char32_t zorynth::TextInput::GetCharacter(int index) const {
  if (index < 0 || index >= m_characterCount) {
    Fatal("TextInput::GetCharacter: index out of range");
  }
  return m_characters[index];
}

zorynth::TextEditKey zorynth::TextInput::GetEditKey(int index) const {
  if (index < 0 || index >= m_editKeyCount) {
    Fatal("TextInput::GetEditKey: index out of range");
  }
  return m_editKeys[index];
}

void zorynth::TextInput::AddCharacter(char32_t character) {
  if (m_pendingCharacterCount < MaxCharacters) {
    m_pendingCharacters[m_pendingCharacterCount] = character;
    m_pendingCharacterCount++;
  }
}

void zorynth::TextInput::AddEditKey(TextEditKey key) {
  if (m_pendingEditKeyCount < MaxEditKeys) {
    m_pendingEditKeys[m_pendingEditKeyCount] = key;
    m_pendingEditKeyCount++;
  }
}
