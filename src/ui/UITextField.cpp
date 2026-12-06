#include "ui/UITextField.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <cmath>
#include <vector>

namespace {
REGISTER_UI_ELEMENT(UITextField);

sf::Vector2f RoundToPixel(sf::Vector2f position) {
  return {std::round(position.x), std::round(position.y)};
}

float FindCaretOffset(const sf::Text &text, std::size_t cursor) {
  const std::vector<sf::Text::ShapedGlyph> &glyphs = text.getShapedGlyphs();
  float offset = 0.f;
  for (std::size_t index = 0; index < glyphs.size(); index++) {
    const sf::Text::ShapedGlyph &shaped = glyphs[index];
    if (shaped.cluster >= cursor) {
      return shaped.position.x;
    }
    offset = shaped.position.x + shaped.glyph.advance;
  }
  return offset;
}
} // namespace

zorynth::UITextField::UITextField() {
  SetFocusable(true);
  RefreshBackgroundColor();
}

void zorynth::UITextField::Describe(FieldVisitor &visitor) {
  UIPanel::Describe(visitor);
  visitor.Field("string", m_string);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UITextField::Describe: character size must be positive");
  }
  SetCharacterSize(static_cast<unsigned>(characterSize));
  visitor.Field("text_color", m_textColor);
  visitor.Field("padding", m_padding);
  visitor.Field("normal_color", m_normalColor);
  visitor.Field("focused_color", m_focusedColor);
  visitor.Field("editing_color", m_editingColor);
  visitor.Field("on_submit", m_onSubmit);
  RefreshBackgroundColor();
}

void zorynth::UITextField::SetString(std::string_view string) {
  m_string = string;
  if (m_isEditing) {
    m_editedString = sf::String::fromUtf8(m_string.begin(), m_string.end());
    m_cursor = m_editedString.getSize();
    RefreshTextOffset();
  }
}

std::string zorynth::UITextField::GetTypedString() const {
  if (!m_isEditing) {
    return m_string;
  }
  const sf::U8String utf8 = m_editedString.toUtf8();
  return std::string(utf8.begin(), utf8.end());
}

void zorynth::UITextField::SetCharacterSize(unsigned characterSize) {
  if (characterSize == 0) {
    Fatal("UITextField::SetCharacterSize: character size must be positive");
  }
  m_characterSize = characterSize;
}

void zorynth::UITextField::StartEditing() {
  m_isEditing = true;
  m_editedString = sf::String::fromUtf8(m_string.begin(), m_string.end());
  m_cursor = m_editedString.getSize();
  RefreshBackgroundColor();
  RefreshTextOffset();
}

void zorynth::UITextField::Submit() {
  if (!m_isEditing) {
    return;
  }
  const sf::U8String utf8 = m_editedString.toUtf8();
  m_string.assign(utf8.begin(), utf8.end());
  m_isEditing = false;
  m_textOffset = 0.f;
  RefreshBackgroundColor();
  if (m_onSubmit.IsBound()) {
    m_onSubmit.Execute();
  }
}

void zorynth::UITextField::CancelEditing() {
  m_isEditing = false;
  m_textOffset = 0.f;
  RefreshBackgroundColor();
}

void zorynth::UITextField::OnInitialize(const GameContext &context) {
  UIPanel::OnInitialize(context);
  m_onSubmit.Bind(context.DataSources, *this);
}

void zorynth::UITextField::OnUpdate(const GameContext &context) {
  UIPanel::OnUpdate(context);
  if (!m_isEditing) {
    return;
  }
  if (context.Input.GetUIActionMap().Cancel.IsPressedThisFrame()) {
    CancelEditing();
    return;
  }
  const TextInput &input = context.Input.GetTextInput();
  InsertCharacters(input);
  for (int index = 0; index < input.GetEditKeyCount() && m_isEditing; index++) {
    ApplyEditKey(input.GetEditKey(index));
  }
  RefreshTextOffset();
}

void zorynth::UITextField::OnCleanUp(const GameContext &context) {
  m_isEditing = false;
  m_onSubmit.Unbind();
  UIPanel::OnCleanUp(context);
}

void zorynth::UITextField::DrawSelf(sf::RenderTarget &target,
                                    sf::RenderStates states) const {
  UIPanel::DrawSelf(target, states);
  if (!m_font.IsValid()) {
    return;
  }
  sf::Text text = BuildText();
  text.setFillColor(m_textColor);
  const sf::FloatRect rect = GetRect();
  const float lineHeight = m_font->GetFont().getLineSpacing(m_characterSize);
  text.setPosition(
      RoundToPixel({rect.position.x + m_padding - m_textOffset,
                    rect.position.y + (rect.size.y - lineHeight) / 2.f}));
  const sf::FloatRect textRect = GetTextRect();
  DrawClipped(target, states, textRect, text);
  if (!m_isEditing) {
    return;
  }
  sf::RectangleShape caret({CaretWidth, lineHeight});
  caret.setPosition(RoundToPixel(
      text.getPosition() + sf::Vector2f(FindCaretOffset(text, m_cursor), 0.f)));
  caret.setFillColor(m_textColor);
  DrawClipped(target, states, textRect, caret);
}

sf::Text zorynth::UITextField::BuildText() const {
  const sf::String displayed =
      m_isEditing ? m_editedString
                  : sf::String::fromUtf8(m_string.begin(), m_string.end());
  return sf::Text(m_font->GetFont(), displayed, m_characterSize);
}

sf::FloatRect zorynth::UITextField::GetTextRect() const {
  const sf::FloatRect rect = GetRect();
  return sf::FloatRect({rect.position.x + m_padding, rect.position.y},
                       {rect.size.x - 2.f * m_padding, rect.size.y});
}

void zorynth::UITextField::RefreshTextOffset() {
  if (!m_isEditing || !m_font.IsValid()) {
    m_textOffset = 0.f;
    return;
  }
  const sf::Text text = BuildText();
  const float caret = FindCaretOffset(text, m_cursor);
  const float visibleWidth = GetTextRect().size.x - CaretWidth;
  if (caret - m_textOffset > visibleWidth) {
    m_textOffset = caret - visibleWidth;
  }
  if (caret < m_textOffset) {
    m_textOffset = caret;
  }
  const float textEnd = FindCaretOffset(text, m_editedString.getSize());
  const float maxOffset = textEnd - visibleWidth;
  if (m_textOffset > maxOffset) {
    m_textOffset = maxOffset > 0.f ? maxOffset : 0.f;
  }
}

void zorynth::UITextField::OnFocusLost() {
  Submit();
  RefreshBackgroundColor();
}

void zorynth::UITextField::OnSubmit() {
  if (!m_isEditing) {
    StartEditing();
  }
}

void zorynth::UITextField::InsertCharacters(const TextInput &input) {
  for (int index = 0; index < input.GetCharacterCount(); index++) {
    m_editedString.insert(m_cursor, sf::String(input.GetCharacter(index)));
    m_cursor++;
  }
}

void zorynth::UITextField::ApplyEditKey(TextEditKey key) {
  switch (key) {
  case TextEditKey::Left:
    if (m_cursor > 0) {
      m_cursor--;
    }
    break;
  case TextEditKey::Right:
    if (m_cursor < m_editedString.getSize()) {
      m_cursor++;
    }
    break;
  case TextEditKey::Home:
    m_cursor = 0;
    break;
  case TextEditKey::End:
    m_cursor = m_editedString.getSize();
    break;
  case TextEditKey::Backspace:
    if (m_cursor > 0) {
      m_cursor--;
      m_editedString.erase(m_cursor);
    }
    break;
  case TextEditKey::Delete:
    if (m_cursor < m_editedString.getSize()) {
      m_editedString.erase(m_cursor);
    }
    break;
  case TextEditKey::Enter:
    Submit();
    break;
  }
}

void zorynth::UITextField::RefreshBackgroundColor() {
  if (m_isEditing) {
    SetBackgroundColor(m_editingColor);
  } else {
    SetBackgroundColor(IsFocused() ? m_focusedColor : m_normalColor);
  }
}
