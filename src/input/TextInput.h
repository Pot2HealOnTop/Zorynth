#ifndef __TEXT_INPUT
#define __TEXT_INPUT

namespace sf {
class Event;
}

namespace zorynth {
enum class TextEditKey { Left, Right, Home, End, Backspace, Delete, Enter };

class TextInput {
public:
  static constexpr int MaxCharacters = 64;
  static constexpr int MaxEditKeys = 64;

  void HandleEvent(const sf::Event &event);
  void Update();

  int GetCharacterCount() const { return m_characterCount; }
  char32_t GetCharacter(int index) const;
  int GetEditKeyCount() const { return m_editKeyCount; }
  TextEditKey GetEditKey(int index) const;

private:
  void AddCharacter(char32_t character);
  void AddEditKey(TextEditKey key);

  char32_t m_pendingCharacters[MaxCharacters]{};
  int m_pendingCharacterCount = 0;
  TextEditKey m_pendingEditKeys[MaxEditKeys]{};
  int m_pendingEditKeyCount = 0;
  char32_t m_characters[MaxCharacters]{};
  int m_characterCount = 0;
  TextEditKey m_editKeys[MaxEditKeys]{};
  int m_editKeyCount = 0;
};
} // namespace zorynth

#endif // __TEXT_INPUT
