#include "ui/UIText.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <cmath>
#include <cstddef>

namespace {
REGISTER_UI_ELEMENT(UIText);

constexpr char32_t Space = U' ';
constexpr char32_t LineBreak = U'\n';

sf::Vector2f RoundToPixel(sf::Vector2f position) {
  return {std::round(position.x), std::round(position.y)};
}

float MeasureAdvance(const sf::Font &font, char32_t character,
                     unsigned characterSize) {
  return font.getGlyph(character, characterSize, false).advance;
}

std::size_t FindWordEnd(const sf::String &string, std::size_t start) {
  std::size_t end = start;
  while (end < string.getSize() && string[end] != Space &&
         string[end] != LineBreak) {
    end++;
  }
  return end;
}

float MeasureWord(const sf::String &string, std::size_t start, std::size_t end,
                  const sf::Font &font, unsigned characterSize) {
  float width = 0.f;
  for (std::size_t index = start; index < end; index++) {
    width += MeasureAdvance(font, string[index], characterSize);
  }
  return width;
}

sf::String WrapString(const sf::String &string, const sf::Font &font,
                      unsigned characterSize, float maxWidth) {
  const float spaceWidth = MeasureAdvance(font, Space, characterSize);
  sf::String wrapped;
  float lineWidth = 0.f;
  bool isLineEmpty = true;
  std::size_t index = 0;
  while (index < string.getSize()) {
    if (string[index] == LineBreak) {
      wrapped += LineBreak;
      lineWidth = 0.f;
      isLineEmpty = true;
      index++;
      continue;
    }
    if (string[index] == Space) {
      index++;
      continue;
    }
    const std::size_t end = FindWordEnd(string, index);
    const float wordWidth =
        MeasureWord(string, index, end, font, characterSize);
    if (!isLineEmpty && lineWidth + spaceWidth + wordWidth > maxWidth) {
      wrapped += LineBreak;
      lineWidth = 0.f;
      isLineEmpty = true;
    }
    if (!isLineEmpty) {
      wrapped += Space;
      lineWidth += spaceWidth;
    }
    wrapped += string.substring(index, end - index);
    lineWidth += wordWidth;
    isLineEmpty = false;
    index = end;
  }
  return wrapped;
}
} // namespace

void zorynth::UIText::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  if (!m_stringValue.HasSource()) {
    m_stringValue.SetValue(m_string);
  }
  visitor.Field("string", m_stringValue);
  if (!m_stringValue.HasSource()) {
    m_string = m_stringValue.GetValue();
  }
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UIText::Describe: character size must be positive");
  }
  SetCharacterSize(static_cast<unsigned>(characterSize));
  visitor.Field("color", m_color);
  visitor.Field("alignment", m_alignment);
  visitor.Field("wrap", m_isWrapping);
}

void zorynth::UIText::BindString(const DataSourceHandle<std::string> &string) {
  m_stringValue.Bind(string);
}

void zorynth::UIText::BindString(DataSource<std::string> &string) {
  m_stringValue.Bind(string);
}

void zorynth::UIText::OnInitialize(const GameContext &context) {
  if (m_stringValue.HasSource()) {
    m_stringValue.Bind(context.DataSources, context.Assets, this);
  }
}

void zorynth::UIText::OnUpdate(const GameContext &) {
  if (m_stringValue.ConsumeChange()) {
    m_string = m_stringValue.GetValue();
  }
}

void zorynth::UIText::OnCleanUp(const GameContext &) { m_stringValue.Unbind(); }

void zorynth::UIText::SetCharacterSize(unsigned characterSize) {
  if (characterSize == 0) {
    Fatal("UIText::SetCharacterSize: character size must be positive");
  }
  m_characterSize = characterSize;
}

bool zorynth::UIText::HasText() const {
  return m_font.IsValid() && !m_string.empty();
}

sf::Text zorynth::UIText::MakeText() const {
  const sf::String string =
      sf::String::fromUtf8(m_string.begin(), m_string.end());
  const float wrapWidth = GetRect().size.x;
  if (!m_isWrapping || wrapWidth <= 0.f) {
    return sf::Text(m_font->GetFont(), string, m_characterSize);
  }
  return sf::Text(
      m_font->GetFont(),
      WrapString(string, m_font->GetFont(), m_characterSize, wrapWidth),
      m_characterSize);
}

float zorynth::UIText::MeasureContentWidth() const {
  const float elementWidth = UIElement::MeasureContentWidth();
  if (!HasText() || m_isWrapping) {
    return elementWidth;
  }
  const sf::FloatRect bounds = MakeText().getLocalBounds();
  const float textWidth = bounds.position.x + bounds.size.x;
  return textWidth > elementWidth ? textWidth : elementWidth;
}

sf::Vector2f zorynth::UIText::ComputeContentSize() const {
  const sf::Vector2f childrenSize = UIElement::ComputeContentSize();
  if (!HasText()) {
    return childrenSize;
  }
  const sf::FloatRect bounds = MakeText().getLocalBounds();
  const sf::Vector2f textSize = bounds.position + bounds.size;
  const float textWidth = m_isWrapping ? 0.f : textSize.x;
  return {textWidth > childrenSize.x ? textWidth : childrenSize.x,
          textSize.y > childrenSize.y ? textSize.y : childrenSize.y};
}

void zorynth::UIText::DrawSelf(sf::RenderTarget &target,
                               sf::RenderStates states) const {
  if (!HasText()) {
    return;
  }
  sf::Text text = MakeText();
  text.setFillColor(m_color);
  const sf::FloatRect rect = GetRect();
  const sf::FloatRect bounds = text.getLocalBounds();
  const sf::Vector2f freeSpace = rect.size - bounds.size;
  text.setPosition(RoundToPixel(rect.position +
                                freeSpace.componentWiseMul(m_alignment) -
                                bounds.position));
  target.draw(text, states);
}
