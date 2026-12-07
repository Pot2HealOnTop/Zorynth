#include "components/ParticleBurstComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace {
constexpr float GoldenRatioFraction = 0.618034f;
constexpr float MinSpeedRatio = 0.5f;
constexpr float MaxAlpha = 255.f;

float SpreadFraction(int index) {
  const float value = static_cast<float>(index) * GoldenRatioFraction;
  return value - std::floor(value);
}

void SetQuad(sf::Vertex *quad, sf::Vector2f center, float halfSize,
             sf::Color color) {
  const sf::Vector2f topLeft = center + sf::Vector2f(-halfSize, -halfSize);
  const sf::Vector2f topRight = center + sf::Vector2f(halfSize, -halfSize);
  const sf::Vector2f bottomRight = center + sf::Vector2f(halfSize, halfSize);
  const sf::Vector2f bottomLeft = center + sf::Vector2f(-halfSize, halfSize);
  const sf::Vector2f corners[] = {topLeft,     topRight,   bottomRight,
                                  bottomRight, bottomLeft, topLeft};
  for (int index = 0;
       index < zorynth::ParticleBurstComponent::VerticesPerParticle; index++) {
    quad[index].position = corners[index];
    quad[index].color = color;
  }
}
} // namespace

REGISTER_COMPONENT(ParticleBurstComponent);

zorynth::ParticleBurstComponent::ParticleBurstComponent(Handle<Entity> owner)
    : RenderableComponent(owner) {}

void zorynth::ParticleBurstComponent::Initialize_impl(const GameContext &) {}

void zorynth::ParticleBurstComponent::CleanUp_impl(const GameContext &) {}

void zorynth::ParticleBurstComponent::Update(const GameContext &context) {
  if (!m_isEmitted) {
    return;
  }
  m_elapsed += context.ElapsedTime;
  if (m_elapsed >= m_lifetime) {
    m_vertices.Count = 0;
    GetOwner().Get().Destroy();
    return;
  }
  MoveParticles(context.ElapsedTime.asSeconds());
  RebuildVertices();
}

void zorynth::ParticleBurstComponent::Emit(sf::Vector2f direction) {
  const sf::Angle base =
      direction == sf::Vector2f{} ? sf::Angle::Zero : direction.angle();
  for (int index = 0; index < m_count; index++) {
    const float fraction = SpreadFraction(index);
    const sf::Angle angle = base + m_spread * (fraction - 0.5f);
    const float speed =
        m_speed * (MinSpeedRatio +
                   (1.f - MinSpeedRatio) * SpreadFraction(index + m_count));
    m_positions[index] = {};
    m_velocities[index] = sf::Vector2f(speed, angle);
  }
  m_elapsed = sf::Time::Zero;
  m_isEmitted = true;
  RebuildVertices();
}

void zorynth::ParticleBurstComponent::MoveParticles(float seconds) {
  const float slowdown = std::fmax(0.f, 1.f - m_drag * seconds);
  for (int index = 0; index < m_count; index++) {
    m_positions[index] += m_velocities[index] * seconds;
    m_velocities[index] *= slowdown;
  }
}

void zorynth::ParticleBurstComponent::RebuildVertices() {
  const float remaining = 1.f - m_elapsed / m_lifetime;
  sf::Color color = m_color;
  color.a = static_cast<std::uint8_t>(static_cast<float>(m_color.a) *
                                      remaining * remaining);
  const float halfSize = m_size * 0.5f;
  for (int index = 0; index < m_count; index++) {
    SetQuad(&m_vertices.Buffer[index * VerticesPerParticle], m_positions[index],
            halfSize, color);
  }
  m_vertices.Count = m_count * VerticesPerParticle;
}

sf::FloatRect zorynth::ParticleBurstComponent::GetDrawableBounds() const {
  const float reach = m_speed * m_lifetime.asSeconds() + m_size;
  return {{-reach, -reach}, {reach * 2.f, reach * 2.f}};
}

void zorynth::ParticleBurstComponent::Vertices::draw(
    sf::RenderTarget &target, sf::RenderStates states) const {
  target.draw(Buffer, static_cast<std::size_t>(Count),
              sf::PrimitiveType::Triangles, states);
}

void zorynth::ParticleBurstComponent::SetCount(int count) {
  if (count <= 0 || count > MaxParticles) {
    Fatal("ParticleBurstComponent::SetCount: count must be in [1, "
          "MaxParticles]");
  }
  m_count = count;
}

void zorynth::ParticleBurstComponent::SetSpeed(float speed) {
  if (speed < 0.f) {
    Fatal("ParticleBurstComponent::SetSpeed: negative speed");
  }
  m_speed = speed;
}

void zorynth::ParticleBurstComponent::SetLifetime(sf::Time lifetime) {
  if (lifetime <= sf::Time::Zero) {
    Fatal("ParticleBurstComponent::SetLifetime: lifetime must be positive");
  }
  m_lifetime = lifetime;
}

void zorynth::ParticleBurstComponent::SetDrag(float drag) {
  if (drag < 0.f) {
    Fatal("ParticleBurstComponent::SetDrag: negative drag");
  }
  m_drag = drag;
}

void zorynth::ParticleBurstComponent::SetSize(float size) {
  if (size <= 0.f) {
    Fatal("ParticleBurstComponent::SetSize: size must be positive");
  }
  m_size = size;
}

void zorynth::ParticleBurstComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  int count = m_count;
  visitor.Field("count", count);
  SetCount(count);
  float speed = m_speed;
  visitor.Field("speed", speed);
  SetSpeed(speed);
  visitor.Field("spread", m_spread);
  sf::Time lifetime = m_lifetime;
  visitor.Field("lifetime", lifetime);
  SetLifetime(lifetime);
  float drag = m_drag;
  visitor.Field("drag", drag);
  SetDrag(drag);
  float size = m_size;
  visitor.Field("size", size);
  SetSize(size);
  visitor.Field("color", m_color);
}
