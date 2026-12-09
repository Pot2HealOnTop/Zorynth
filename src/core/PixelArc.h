#ifndef __PIXEL_ARC
#define __PIXEL_ARC

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class PixelArc {
public:
  void Build(sf::VertexArray &vertices, sf::Angle start,
             sf::Angle covered) const;

  void SetColor(sf::Color color);
  sf::Color GetColor() const { return m_color; }

  void SetRadii(float inner, float outer);
  float GetInnerRadius() const { return m_innerRadius; }
  float GetOuterRadius() const { return m_outerRadius; }

  void SetTexelSize(float texelSize);
  float GetTexelSize() const { return m_texelSize; }

private:
  enum class Cell { Empty, Fill, Edge };

  Cell Classify(sf::Vector2f point, sf::Angle start, sf::Angle covered) const;
  void AppendRun(sf::VertexArray &vertices, int fromX, int toX, int y,
                 Cell cell) const;

  sf::Color m_color = sf::Color::White;
  sf::Color m_edgeColor = sf::Color::White;
  float m_innerRadius = 0.f;
  float m_outerRadius = 0.f;
  float m_texelSize = 1.f;
};
} // namespace zorynth

#endif // __PIXEL_ARC
