#ifndef __SLASH_WAVE_TRAIL_COMPONENT
#define __SLASH_WAVE_TRAIL_COMPONENT

#include "components/RenderableComponent.h"
#include "core/Handle.h"
#include "core/PixelArc.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Angle.hpp>

namespace zorynth {
class SlashWaveComponent;

class SlashWaveTrailComponent : public RenderableComponent {
public:
  explicit SlashWaveTrailComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetWave(Handle<SlashWaveComponent> wave);
  Handle<SlashWaveComponent> GetWave() { return m_wave; }
  Handle<const SlashWaveComponent> GetWave() const { return m_wave; }

  void SetColor(sf::Color color) { m_arc.SetColor(color); }
  sf::Color GetColor() const { return m_arc.GetColor(); }

  void SetRadii(float inner, float outer) { m_arc.SetRadii(inner, outer); }
  float GetInnerRadius() const { return m_arc.GetInnerRadius(); }
  float GetOuterRadius() const { return m_arc.GetOuterRadius(); }

  void SetTexelSize(float texelSize) { m_arc.SetTexelSize(texelSize); }
  float GetTexelSize() const { return m_arc.GetTexelSize(); }

  void SetLength(sf::Angle length);
  sf::Angle GetLength() const { return m_length; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_vertices; }
  sf::FloatRect GetDrawableBounds() const override {
    return m_vertices.getBounds();
  }

private:
  Handle<SlashWaveComponent> m_wave;
  sf::VertexArray m_vertices;
  PixelArc m_arc;
  sf::Angle m_length = sf::degrees(120.f);
};
} // namespace zorynth

#endif // __SLASH_WAVE_TRAIL_COMPONENT
