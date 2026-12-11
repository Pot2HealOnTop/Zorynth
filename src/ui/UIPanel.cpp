#include "ui/UIPanel.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

REGISTER_UI_ELEMENT(UIPanel);

namespace {
void SplitInThree(float start, float end, float startMargin, float endMargin,
                  float (&cuts)[4]) {
  cuts[0] = start;
  cuts[1] = start + startMargin;
  cuts[2] = end - endMargin;
  cuts[3] = end;
}

int AppendQuad(sf::Vertex *vertices, int count, sf::FloatRect destination,
               sf::FloatRect source, sf::Color color) {
  const sf::Vector2f destinationCorners[4] = {
      destination.position,
      {destination.position.x + destination.size.x, destination.position.y},
      destination.position + destination.size,
      {destination.position.x, destination.position.y + destination.size.y}};
  const sf::Vector2f sourceCorners[4] = {
      source.position,
      {source.position.x + source.size.x, source.position.y},
      source.position + source.size,
      {source.position.x, source.position.y + source.size.y}};
  const int cornerOrder[6] = {0, 1, 2, 0, 2, 3};
  for (int index = 0; index < 6; index++) {
    const int corner = cornerOrder[index];
    vertices[count] = {destinationCorners[corner], color,
                       sourceCorners[corner]};
    count++;
  }
  return count;
}
} // namespace

void zorynth::UIPanel::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("background_color", m_backgroundColor);
  visitor.Field("outline_color", m_outlineColor);
  float outlineThickness = m_outlineThickness;
  visitor.Field("outline_thickness", outlineThickness);
  SetOutlineThickness(outlineThickness);
  if (!m_textureValue.HasSource()) {
    m_textureValue.SetValue(m_texture);
  }
  visitor.Field("texture", m_textureValue);
  if (!m_textureValue.HasSource()) {
    m_texture = m_textureValue.GetValue();
    m_textureValue.SetValue({});
  }
  if (!m_textureAreaValue.HasSource()) {
    m_textureAreaValue.SetValue(m_textureArea);
  }
  visitor.Field("area", m_textureAreaValue);
  if (!m_textureAreaValue.HasSource()) {
    m_textureArea = m_textureAreaValue.GetValue();
    m_textureAreaValue.SetValue({});
  }
  sf::Vector2i sliceTopLeft = m_sliceTopLeft;
  sf::Vector2i sliceBottomRight = m_sliceBottomRight;
  visitor.Field("slice_top_left", sliceTopLeft);
  visitor.Field("slice_bottom_right", sliceBottomRight);
  SetSlice(sliceTopLeft, sliceBottomRight);
  float texelSize = m_texelSize;
  visitor.Field("texel_size", texelSize);
  SetTexelSize(texelSize);
}

void zorynth::UIPanel::BindTexture(
    const DataSourceHandle<AssetHandle<TextureAsset>> &texture) {
  m_textureValue.Bind(texture);
}

void zorynth::UIPanel::BindTexture(
    DataSource<AssetHandle<TextureAsset>> &texture) {
  m_textureValue.Bind(texture);
}

void zorynth::UIPanel::OnInitialize(const GameContext &context) {
  if (m_textureValue.HasSource()) {
    m_textureValue.Bind(context.DataSources, context.Assets, this);
  }
  if (m_textureAreaValue.HasSource()) {
    m_textureAreaValue.Bind(context.DataSources, context.Assets, this);
  }
}

void zorynth::UIPanel::OnUpdate(const GameContext &) {
  if (m_textureValue.ConsumeChange()) {
    m_texture = m_textureValue.GetValue();
  }
  if (m_textureAreaValue.ConsumeChange()) {
    m_textureArea = m_textureAreaValue.GetValue();
  }
}

void zorynth::UIPanel::OnCleanUp(const GameContext &) {
  m_textureValue.Unbind();
  m_textureAreaValue.Unbind();
}

void zorynth::UIPanel::SetOutlineThickness(float thickness) {
  if (thickness < 0.f) {
    Fatal("UIPanel::SetOutlineThickness: thickness must not be negative");
  }
  m_outlineThickness = thickness;
}

void zorynth::UIPanel::SetTexelSize(float texelSize) {
  if (texelSize <= 0.f) {
    Fatal("UIPanel::SetTexelSize: texel size must be positive");
  }
  m_texelSize = texelSize;
}

void zorynth::UIPanel::SetSlice(sf::Vector2i topLeft,
                                sf::Vector2i bottomRight) {
  if (topLeft.x < 0 || topLeft.y < 0 || bottomRight.x < 0 ||
      bottomRight.y < 0) {
    Fatal("UIPanel::SetSlice: margins must not be negative");
  }
  m_sliceTopLeft = topLeft;
  m_sliceBottomRight = bottomRight;
}

void zorynth::UIPanel::DrawSelf(sf::RenderTarget &target,
                                sf::RenderStates states) const {
  const sf::Texture *texture = FindTexture();
  if (texture != nullptr && HasSlice()) {
    DrawSliced(target, states, *texture);
    return;
  }
  const sf::FloatRect rect = GetRect();
  m_shape.setPosition(rect.position);
  m_shape.setSize(rect.size);
  m_shape.setFillColor(m_backgroundColor);
  m_shape.setOutlineColor(m_outlineColor);
  m_shape.setOutlineThickness(-m_outlineThickness);
  m_shape.setTexture(texture, true);
  if (HasTextureArea()) {
    m_shape.setTextureRect(m_textureArea);
  }
  target.draw(m_shape, states);
}

const sf::Texture *zorynth::UIPanel::FindTexture() const {
  if (!m_texture.IsValid()) {
    return nullptr;
  }
  return &m_texture->GetTexture();
}

void zorynth::UIPanel::DrawSliced(sf::RenderTarget &target,
                                  sf::RenderStates states,
                                  const sf::Texture &texture) const {
  const sf::FloatRect rect = GetRect();
  const sf::FloatRect source =
      HasTextureArea() ? sf::FloatRect(m_textureArea)
                       : sf::FloatRect({}, sf::Vector2f(texture.getSize()));
  const sf::Vector2f topLeft(m_sliceTopLeft);
  const sf::Vector2f bottomRight(m_sliceBottomRight);
  const sf::Vector2f scaledTopLeft = topLeft * m_texelSize;
  const sf::Vector2f scaledBottomRight = bottomRight * m_texelSize;
  float destinationX[4];
  float destinationY[4];
  float sourceX[4];
  float sourceY[4];
  SplitInThree(rect.position.x, rect.position.x + rect.size.x, scaledTopLeft.x,
               scaledBottomRight.x, destinationX);
  SplitInThree(rect.position.y, rect.position.y + rect.size.y, scaledTopLeft.y,
               scaledBottomRight.y, destinationY);
  SplitInThree(source.position.x, source.position.x + source.size.x, topLeft.x,
               bottomRight.x, sourceX);
  SplitInThree(source.position.y, source.position.y + source.size.y, topLeft.y,
               bottomRight.y, sourceY);
  int count = 0;
  for (int row = 0; row < 3; row++) {
    for (int column = 0; column < 3; column++) {
      const sf::FloatRect destination(
          {destinationX[column], destinationY[row]},
          {destinationX[column + 1] - destinationX[column],
           destinationY[row + 1] - destinationY[row]});
      const sf::FloatRect sourcePart({sourceX[column], sourceY[row]},
                                     {sourceX[column + 1] - sourceX[column],
                                      sourceY[row + 1] - sourceY[row]});
      count = AppendQuad(m_sliceVertices, count, destination, sourcePart,
                         m_backgroundColor);
    }
  }
  states.texture = &texture;
  target.draw(m_sliceVertices, static_cast<std::size_t>(count),
              sf::PrimitiveType::Triangles, states);
}
