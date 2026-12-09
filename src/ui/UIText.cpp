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

float ComputeScrollStart(float freeSpace, float alignment, float direction) {
  if (freeSpace >= 0.f) {
    return freeSpace * alignment;
  }
  return direction < 0.f ? freeSpace : 0.f;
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
  visitor.Field("scroll", m_scroll);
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

void zorynth::UIText::OnUpdate(const GameContext &context) {
  if (m_stringValue.ConsumeChange()) {
    m_string = m_stringValue.GetValue();
    m_scrollTime = sf::Time::Zero;
  }
  UpdateScroll(context.ElapsedTime);
}

sf::Vector2f zorynth::UIText::MeasureOverflow() const {
  if (!HasText()) {
    return {};
  }
  const sf::FloatRect bounds = MakeText().getLocalBounds();
  const sf::Vector2f overflow = bounds.size - GetRect().size;
  return {overflow.x > 0.f ? overflow.x : 0.f,
          overflow.y > 0.f ? overflow.y : 0.f};
}

void zorynth::UIText::UpdateScroll(sf::Time elapsed) {
  m_scrollDistance = 0.f;
  if (!m_scroll.IsValid()) {
    return;
  }
  const TextScroll &scroll = m_scroll->GetValue();
  const sf::Vector2f overflow = MeasureOverflow();
  const float maxDistance = overflow.x * std::fabs(scroll.Direction.x) +
                            overflow.y * std::fabs(scroll.Direction.y);
  if (maxDistance <= 0.f) {
    m_scrollTime = sf::Time::Zero;
    return;
  }
  const sf::Time travel = sf::seconds(maxDistance / scroll.Speed);
  const sf::Time cycle = scroll.StartPause + travel + scroll.EndPause;
  m_scrollTime = (m_scrollTime + elapsed) % cycle;
  if (m_scrollTime <= scroll.StartPause) {
    return;
  }
  const float scrolled =
      (m_scrollTime - scroll.StartPause).asSeconds() * scroll.Speed;
  m_scrollDistance = scrolled < maxDistance ? scrolled : maxDistance;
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
  if (!m_scroll.IsValid() || MeasureOverflow() == sf::Vector2f{}) {
    text.setPosition(RoundToPixel(rect.position +
                                  freeSpace.componentWiseMul(m_alignment) -
                                  bounds.position));
    target.draw(text, states);
    return;
  }
  const sf::Vector2f direction = m_scroll->GetValue().Direction;
  const sf::Vector2f start(
      ComputeScrollStart(freeSpace.x, m_alignment.x, direction.x),
      ComputeScrollStart(freeSpace.y, m_alignment.y, direction.y));
  text.setPosition(RoundToPixel(rect.position + start - bounds.position -
                                direction * m_scrollDistance));
  DrawClipped(target, states, rect, text);
}
