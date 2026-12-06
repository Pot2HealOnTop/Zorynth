#include "ui/UIText.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <cmath>

namespace {
const zorynth::UIElementRegistration<zorynth::UIText> Registration("UIText");

sf::Vector2f RoundToPixel(sf::Vector2f position) {
  return {std::round(position.x), std::round(position.y)};
}
} // namespace

void zorynth::UIText::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("string", m_string);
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

void zorynth::UIText::SetCharacterSize(unsigned characterSize) {
  if (characterSize == 0) {
    Fatal("UIText::SetCharacterSize: character size must be positive");
  }
  m_characterSize = characterSize;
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
