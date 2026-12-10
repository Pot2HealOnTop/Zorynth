#ifndef __AURA_VISUAL_COMPONENT
#define __AURA_VISUAL_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/ShaderAsset.h"
#include "components/RenderableComponent.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class AuraVisualComponent : public RenderableComponent {
public:
  explicit AuraVisualComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }
  void SetColor(sf::Color color) { m_color = color; }
  sf::Color GetColor() const { return m_color; }
  void SetPulseSpeed(float pulseSpeed);
  float GetPulseSpeed() const { return m_pulseSpeed; }
  void SetNoise(float noise);
  float GetNoise() const { return m_noise; }
  void SetPixelSize(float pixelSize);
  float GetPixelSize() const { return m_pixelSize; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;
  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

  const sf::Drawable &GetDrawable() const override { return m_quad; }
  sf::FloatRect GetDrawableBounds() const override {
    return m_quad.getBounds();
  }

private:
  void RebuildQuad();

  AssetHandle<ShaderAsset> m_shader;
  sf::VertexArray m_quad{sf::PrimitiveType::TriangleStrip, 4};
  float m_radius = 100.f;
  sf::Color m_color = sf::Color::White;
  float m_pulseSpeed = 1.f;
  float m_noise = 0.5f;
  float m_pixelSize = 3.f;
  sf::Time m_time = sf::Time::Zero;
};
} // namespace zorynth

#endif // __AURA_VISUAL_COMPONENT
