#ifndef __SLASH_TRAIL_COMPONENT
#define __SLASH_TRAIL_COMPONENT

#include "components/RenderableComponent.h"
#include "core/Handle.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class SlashComponent;

class SlashTrailComponent : public RenderableComponent {
public:
  static constexpr int AlphaLevels = 4;

  SlashTrailComponent(Handle<Entity> owner, Handle<Transform> transform,
                      Handle<SlashComponent> slash);

  void Update(const GameContext &context) override;

  void SetColor(sf::Color color) { m_color = color; }
  sf::Color GetColor() const { return m_color; }

  void SetRadii(float inner, float outer);
  float GetInnerRadius() const { return m_innerRadius; }
  float GetOuterRadius() const { return m_outerRadius; }

  void SetTexelSize(float texelSize);
  float GetTexelSize() const { return m_texelSize; }

  void SetLength(sf::Angle length);
  sf::Angle GetLength() const { return m_length; }

  void SetFadeDuration(sf::Time duration);
  sf::Time GetFadeDuration() const { return m_fadeDuration; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_vertices; }

private:
  void Rebuild(float fade);
  void AppendQuad(sf::Angle from, sf::Angle to, float inner, float outer,
                  sf::Color color);

  Handle<SlashComponent> m_slash;
  sf::VertexArray m_vertices;
  sf::Color m_color = sf::Color::White;
  float m_innerRadius = 0.f;
  float m_outerRadius = 0.f;
  float m_texelSize = 1.f;
  sf::Angle m_length = sf::degrees(360.f);
  sf::Angle m_segment = sf::degrees(4.f);
  sf::Time m_fadeDuration = sf::seconds(0.1f);
  sf::Time m_fadeElapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __SLASH_TRAIL_COMPONENT
