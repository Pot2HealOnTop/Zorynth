#include "core/PixelArc.h"
#include "core/Fatal.h"
#include <cstdint>

namespace {
sf::Color Lighten(sf::Color color) {
  return {static_cast<std::uint8_t>(color.r + (255 - color.r) / 2),
          static_cast<std::uint8_t>(color.g + (255 - color.g) / 2),
          static_cast<std::uint8_t>(color.b + (255 - color.b) / 2), color.a};
}
} // namespace

void zorynth::PixelArc::Build(sf::VertexArray &vertices, sf::Angle start,
                              sf::Angle covered) const {
  if (covered <= sf::Angle::Zero) {
    return;
  }
  const int extent = static_cast<int>(m_outerRadius / m_texelSize) + 1;

  for (int y = -extent; y < extent; y++) {
    int runStart = -extent;
    Cell runCell = Cell::Empty;
    for (int x = -extent; x <= extent; x++) {
      const sf::Vector2f center{(static_cast<float>(x) + 0.5f) * m_texelSize,
                                (static_cast<float>(y) + 0.5f) * m_texelSize};
      const Cell cell =
          x == extent ? Cell::Empty : Classify(center, start, covered);
      if (cell == runCell) {
        continue;
      }
      if (runCell != Cell::Empty) {
        AppendRun(vertices, runStart, x, y, runCell);
      }
      runStart = x;
      runCell = cell;
    }
  }
}

void zorynth::PixelArc::SetColor(sf::Color color) {
  m_color = color;
  m_edgeColor = Lighten(color);
}

void zorynth::PixelArc::SetRadii(float inner, float outer) {
  if (inner < 0.f || inner > outer) {
    Fatal("PixelArc::SetRadii: invalid radii");
  }
  m_innerRadius = inner;
  m_outerRadius = outer;
}

void zorynth::PixelArc::SetTexelSize(float texelSize) {
  if (texelSize <= 0.f) {
    Fatal("PixelArc::SetTexelSize: texel size must be positive");
  }
  m_texelSize = texelSize;
}

zorynth::PixelArc::Cell zorynth::PixelArc::Classify(sf::Vector2f point,
                                                    sf::Angle start,
                                                    sf::Angle covered) const {
  const float radius = point.length();
  if (radius > m_outerRadius || radius < m_innerRadius) {
    return Cell::Empty;
  }
  const sf::Angle offset = (point.angle() - start).wrapUnsigned();
  if (offset > covered) {
    return Cell::Empty;
  }
  const float progress = offset / covered;
  const float maxWidth = m_outerRadius - m_innerRadius;
  const float width = m_texelSize + (maxWidth - m_texelSize) * progress;
  if (radius < m_outerRadius - width) {
    return Cell::Empty;
  }
  return radius > m_outerRadius - m_texelSize ? Cell::Edge : Cell::Fill;
}

void zorynth::PixelArc::AppendRun(sf::VertexArray &vertices, int fromX, int toX,
                                  int y, Cell cell) const {
  const sf::Color color = cell == Cell::Edge ? m_edgeColor : m_color;
  const float left = static_cast<float>(fromX) * m_texelSize;
  const float right = static_cast<float>(toX) * m_texelSize;
  const float top = static_cast<float>(y) * m_texelSize;
  const float bottom = top + m_texelSize;
  vertices.append({{left, top}, color});
  vertices.append({{right, top}, color});
  vertices.append({{right, bottom}, color});
  vertices.append({{left, top}, color});
  vertices.append({{right, bottom}, color});
  vertices.append({{left, bottom}, color});
}
