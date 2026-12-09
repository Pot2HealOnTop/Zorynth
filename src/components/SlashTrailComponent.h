#ifndef __SLASH_TRAIL_COMPONENT
#define __SLASH_TRAIL_COMPONENT

#include "components/RenderableComponent.h"
#include "core/Handle.h"
#include "core/PixelArc.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class AttackComponent;

class SlashTrailComponent : public RenderableComponent {
public:
  explicit SlashTrailComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSlash(Handle<AttackComponent> slash);
  Handle<AttackComponent> GetSlash() { return m_slash; }
  Handle<const AttackComponent> GetSlash() const { return m_slash; }

  void SetCenteredOnParent(bool isCenteredOnParent) {
    m_isCenteredOnParent = isCenteredOnParent;
  }
  bool IsCenteredOnParent() const { return m_isCenteredOnParent; }

  void SetColor(sf::Color color) { m_arc.SetColor(color); }
  sf::Color GetColor() const { return m_arc.GetColor(); }

  void SetRadii(float inner, float outer) { m_arc.SetRadii(inner, outer); }
  float GetInnerRadius() const { return m_arc.GetInnerRadius(); }
  float GetOuterRadius() const { return m_arc.GetOuterRadius(); }

  void SetTexelSize(float texelSize) { m_arc.SetTexelSize(texelSize); }
  float GetTexelSize() const { return m_arc.GetTexelSize(); }

  void SetLength(sf::Angle length);
  sf::Angle GetLength() const { return m_length; }

  void SetRetractDuration(sf::Time duration);
  sf::Time GetRetractDuration() const { return m_retractDuration; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_vertices; }
  sf::FloatRect GetDrawableBounds() const override {
    return m_vertices.getBounds();
  }
  Handle<const Transform> GetDrawTransform() const override;

private:
  void Rebuild(float retract);

  Handle<AttackComponent> m_slash;
  bool m_isCenteredOnParent = false;
  sf::VertexArray m_vertices;
  PixelArc m_arc;
  sf::Angle m_length = sf::degrees(360.f);
  sf::Time m_retractDuration = sf::seconds(0.1f);
  sf::Time m_retractElapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __SLASH_TRAIL_COMPONENT
