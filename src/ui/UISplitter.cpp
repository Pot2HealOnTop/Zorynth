#include "ui/UISplitter.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"

namespace {
REGISTER_UI_ELEMENT(UISplitter);
} // namespace

void zorynth::UISplitter::Describe(FieldVisitor &visitor) {
  UIPanel::Describe(visitor);
  std::string axis(m_isVertical ? VerticalAxis : HorizontalAxis);
  visitor.Field("axis", axis);
  if (axis != HorizontalAxis && axis != VerticalAxis) {
    Fatal("UISplitter::Describe: axis must be 'x' or 'y', got '" + axis + "'");
  }
  m_isVertical = axis == VerticalAxis;
  float minOffset = m_minOffset;
  float maxOffset = m_maxOffset;
  visitor.Field("min_offset", minOffset);
  visitor.Field("max_offset", maxOffset);
  SetOffsetRange(minOffset, maxOffset);
}

void zorynth::UISplitter::SetOffsetRange(float minOffset, float maxOffset) {
  if (minOffset > maxOffset) {
    Fatal("UISplitter::SetOffsetRange: min offset is above max offset");
  }
  m_minOffset = minOffset;
  m_maxOffset = maxOffset;
  SetOffset(m_offset);
}

void zorynth::UISplitter::SetOffset(float offset) {
  if (offset < m_minOffset) {
    offset = m_minOffset;
  }
  if (offset > m_maxOffset) {
    offset = m_maxOffset;
  }
  m_offset = offset;
  if (!IsInitialized()) {
    return;
  }
  sf::Vector2f position = m_basePosition;
  if (m_isVertical) {
    position.y += m_offset;
  } else {
    position.x += m_offset;
  }
  SetPosition(position);
}

void zorynth::UISplitter::OnInitialize(const GameContext &context) {
  UIPanel::OnInitialize(context);
  m_basePosition = GetPosition();
  SetOffset(m_offset);
}

bool zorynth::UISplitter::OnPointerPressed(sf::Vector2f point) {
  m_pressCoordinate = GetAxisCoordinate(point);
  m_pressOffset = m_offset;
  return true;
}

void zorynth::UISplitter::OnPointerDragged(sf::Vector2f point) {
  SetOffset(m_pressOffset + GetAxisCoordinate(point) - m_pressCoordinate);
}

float zorynth::UISplitter::GetAxisCoordinate(sf::Vector2f point) const {
  return m_isVertical ? point.y : point.x;
}
