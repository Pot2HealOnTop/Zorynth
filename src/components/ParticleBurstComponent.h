#ifndef __PARTICLE_BURST_COMPONENT
#define __PARTICLE_BURST_COMPONENT

#include "components/RenderableComponent.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class ParticleBurstComponent : public RenderableComponent {
public:
  static constexpr int MaxParticles = 32;
  static constexpr int VerticesPerParticle = 6;

  explicit ParticleBurstComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Emit(sf::Vector2f direction);
  bool IsEmitted() const { return m_isEmitted; }

  void SetCount(int count);
  int GetCount() const { return m_count; }

  void SetSpeed(float speed);
  float GetSpeed() const { return m_speed; }

  void SetSpread(sf::Angle spread) { m_spread = spread; }
  sf::Angle GetSpread() const { return m_spread; }

  void SetLifetime(sf::Time lifetime);
  sf::Time GetLifetime() const { return m_lifetime; }

  void SetDrag(float drag);
  float GetDrag() const { return m_drag; }

  void SetSize(float size);
  float GetSize() const { return m_size; }

  void SetColor(sf::Color color) { m_color = color; }
  sf::Color GetColor() const { return m_color; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_vertices; }
  sf::FloatRect GetDrawableBounds() const override;

private:
  class Vertices : public sf::Drawable {
  public:
    sf::Vertex Buffer[MaxParticles * VerticesPerParticle]{};
    int Count = 0;

  protected:
    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
  };

  void MoveParticles(float seconds);
  void RebuildVertices();

  int m_count = 8;
  float m_speed = 200.f;
  sf::Angle m_spread = sf::degrees(60.f);
  sf::Time m_lifetime = sf::seconds(0.3f);
  float m_drag = 4.f;
  float m_size = 3.f;
  sf::Color m_color = sf::Color::White;
  sf::Vector2f m_positions[MaxParticles]{};
  sf::Vector2f m_velocities[MaxParticles]{};
  sf::Time m_elapsed = sf::Time::Zero;
  bool m_isEmitted = false;
  Vertices m_vertices;
};
} // namespace zorynth

#endif // __PARTICLE_BURST_COMPONENT
