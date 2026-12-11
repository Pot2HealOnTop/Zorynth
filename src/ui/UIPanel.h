#ifndef __UI_PANEL
#define __UI_PANEL

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "data/BindableValue.h"
#include "data/DataSourceHandle.h"
#include "ui/UIElement.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Vertex.hpp>

namespace zorynth {
class UIPanel : public UIElement {
public:
  void Describe(FieldVisitor &visitor) override;

  void SetBackgroundColor(sf::Color color) { m_backgroundColor = color; }
  sf::Color GetBackgroundColor() const { return m_backgroundColor; }

  void SetOutlineColor(sf::Color color) { m_outlineColor = color; }
  sf::Color GetOutlineColor() const { return m_outlineColor; }

  void SetOutlineThickness(float thickness);
  float GetOutlineThickness() const { return m_outlineThickness; }

  void SetTexture(const AssetHandle<TextureAsset> &texture) {
    m_texture = texture;
  }
  const AssetHandle<TextureAsset> &GetTexture() const { return m_texture; }

  void BindTexture(const DataSourceHandle<AssetHandle<TextureAsset>> &texture);
  void BindTexture(DataSource<AssetHandle<TextureAsset>> &texture);
  void UnbindTexture() { m_textureValue.Unbind(); }
  bool IsTextureBound() const { return m_textureValue.IsBound(); }

  void SetTextureArea(sf::IntRect area) { m_textureArea = area; }
  sf::IntRect GetTextureArea() const { return m_textureArea; }

  void SetSlice(sf::Vector2i topLeft, sf::Vector2i bottomRight);
  sf::Vector2i GetSliceTopLeft() const { return m_sliceTopLeft; }
  sf::Vector2i GetSliceBottomRight() const { return m_sliceBottomRight; }
  void SetTexelSize(float texelSize);
  float GetTexelSize() const { return m_texelSize; }

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  const sf::Texture *FindTexture() const;
  bool HasTextureArea() const { return m_textureArea.size != sf::Vector2i{}; }
  bool HasSlice() const {
    return m_sliceTopLeft != sf::Vector2i{} ||
           m_sliceBottomRight != sf::Vector2i{};
  }
  void DrawSliced(sf::RenderTarget &target, sf::RenderStates states,
                  const sf::Texture &texture) const;

  static constexpr int SliceVertexCount = 54;

  sf::Color m_backgroundColor = sf::Color::White;
  sf::Color m_outlineColor = sf::Color::Transparent;
  float m_outlineThickness = 0.f;
  AssetHandle<TextureAsset> m_texture;
  BindableValue<AssetHandle<TextureAsset>> m_textureValue;
  sf::IntRect m_textureArea{};
  BindableValue<sf::IntRect> m_textureAreaValue;
  sf::Vector2i m_sliceTopLeft{};
  sf::Vector2i m_sliceBottomRight{};
  float m_texelSize = 1.f;
  mutable sf::RectangleShape m_shape;
  mutable sf::Vertex m_sliceVertices[SliceVertexCount]{};
};
} // namespace zorynth

#endif // __UI_PANEL
