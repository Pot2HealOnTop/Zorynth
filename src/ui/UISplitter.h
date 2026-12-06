#ifndef __UI_SPLITTER
#define __UI_SPLITTER

#include "ui/UIPanel.h"
#include <SFML/System/Vector2.hpp>
#include <string>
#include <string_view>

namespace zorynth {
class UISplitter : public UIPanel {
public:
  static constexpr std::string_view HorizontalAxis = "x";
  static constexpr std::string_view VerticalAxis = "y";

  void Describe(FieldVisitor &visitor) override;

  void SetVertical(bool isVertical) { m_isVertical = isVertical; }
  bool IsVertical() const { return m_isVertical; }
  void SetOffsetRange(float minOffset, float maxOffset);
  float GetMinOffset() const { return m_minOffset; }
  float GetMaxOffset() const { return m_maxOffset; }
  void SetOffset(float offset);
  float GetOffset() const { return m_offset; }

protected:
  void OnInitialize(const GameContext &context) override;
  bool OnPointerPressed(sf::Vector2f point) override;
  void OnPointerDragged(sf::Vector2f point) override;

private:
  float GetAxisCoordinate(sf::Vector2f point) const;

  bool m_isVertical = false;
  float m_minOffset = 0.f;
  float m_maxOffset = 0.f;
  float m_offset = 0.f;
  sf::Vector2f m_basePosition;
  float m_pressCoordinate = 0.f;
  float m_pressOffset = 0.f;
};
} // namespace zorynth

#endif // __UI_SPLITTER
