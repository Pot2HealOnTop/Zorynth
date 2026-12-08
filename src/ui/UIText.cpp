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

namespace {
REGISTER_UI_ELEMENT(UIText);

sf::Vector2f RoundToPixel(sf::Vector2f position) {
  return {std::round(position.x), std::round(position.y)};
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

float zorynth::UIText::MeasureContentWidth() const {
  const float elementWidth = UIElement::MeasureContentWidth();
  if (!m_font.IsValid() || m_string.empty()) {
    return elementWidth;
  }
  const sf::Text text(m_font->GetFont(),
                      sf::String::fromUtf8(m_string.begin(), m_string.end()),
                      m_characterSize);
  const sf::FloatRect bounds = text.getLocalBounds();
  const float textWidth = bounds.position.x + bounds.size.x;
  return textWidth > elementWidth ? textWidth : elementWidth;
}

sf::Vector2f zorynth::UIText::ComputeContentSize() const {
  const sf::Vector2f childrenSize = UIElement::ComputeContentSize();
  if (!m_font.IsValid() || m_string.empty()) {
    return childrenSize;
  }
  const sf::Text text(m_font->GetFont(),
                      sf::String::fromUtf8(m_string.begin(), m_string.end()),
                      m_characterSize);
  const sf::FloatRect bounds = text.getLocalBounds();
  const sf::Vector2f textSize = bounds.position + bounds.size;
  return {textSize.x > childrenSize.x ? textSize.x : childrenSize.x,
          textSize.y > childrenSize.y ? textSize.y : childrenSize.y};
}

void zorynth::UIText::DrawSelf(sf::RenderTarget &target,
                               sf::RenderStates states) const {
  if (!m_font.IsValid() || m_string.empty()) {
    return;
  }
  sf::Text text(m_font->GetFont(),
                sf::String::fromUtf8(m_string.begin(), m_string.end()),
                m_characterSize);
  text.setFillColor(m_color);
  const sf::FloatRect rect = GetRect();
  const sf::FloatRect bounds = text.getLocalBounds();
  const sf::Vector2f freeSpace = rect.size - bounds.size;
  text.setPosition(RoundToPixel(rect.position +
                                freeSpace.componentWiseMul(m_alignment) -
                                bounds.position));
  target.draw(text, states);
}
