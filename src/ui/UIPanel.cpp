#include "ui/UIPanel.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>

REGISTER_UI_ELEMENT(UIPanel);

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

void zorynth::UIPanel::DrawSelf(sf::RenderTarget &target,
                                sf::RenderStates states) const {
  const sf::FloatRect rect = GetRect();
  m_shape.setPosition(rect.position);
  m_shape.setSize(rect.size);
  m_shape.setFillColor(m_backgroundColor);
  m_shape.setOutlineColor(m_outlineColor);
  m_shape.setOutlineThickness(-m_outlineThickness);
  m_shape.setTexture(FindTexture(), true);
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
