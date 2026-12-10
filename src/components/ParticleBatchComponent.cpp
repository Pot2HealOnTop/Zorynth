#include "components/ParticleBatchComponent.h"
#include "assets/AssetManager.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include <SFML/Graphics/Glsl.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace {
constexpr std::string_view ShaderPath = "assets/shaders/particles.vert";
constexpr float GoldenRatioFraction = 0.618034f;
constexpr float MinSpeedRatio = 0.5f;
const sf::Time RewindThreshold = sf::seconds(600.f);

float SpreadFraction(int index) {
  const float value = static_cast<float>(index) * GoldenRatioFraction;
  return value - std::floor(value);
}

sf::Color EncodeBirthTimeAndColor(sf::Time time, int colorIndex) {
  const auto milliseconds = static_cast<std::uint32_t>(time.asMilliseconds());
  return {static_cast<std::uint8_t>(milliseconds >> 16),
          static_cast<std::uint8_t>(milliseconds >> 8),
          static_cast<std::uint8_t>(milliseconds),
          static_cast<std::uint8_t>(colorIndex)};
}
} // namespace

zorynth::ParticleBatchComponent::ParticleBatchComponent(Handle<Entity> owner)
    : RenderableComponent(owner) {}

void zorynth::ParticleBatchComponent::Initialize_impl(
    const GameContext &context) {
  const SoftAsset<ShaderAsset> shader =
      context.Assets.FindByPath<ShaderAsset>(ShaderPath);
  if (shader.GetKey().IsNull()) {
    Fatal("ParticleBatchComponent::Initialize_impl: missing particle shader");
  }
  m_shader = context.Assets.Load(shader.GetKey());
  if (!m_vertexBuffer.create(MaxVertices)) {
    Fatal("ParticleBatchComponent::Initialize_impl: vertex buffer creation "
          "failed");
  }
  MarkDirty(0, MaxVertices);
  UploadDirtyVertices();
}

void zorynth::ParticleBatchComponent::CleanUp_impl(const GameContext &) {
  m_shader = {};
}

void zorynth::ParticleBatchComponent::Update(const GameContext &context) {
  m_time += context.ElapsedTime;
  RewindWhenIdle();
  UploadDirtyVertices();
}

void zorynth::ParticleBatchComponent::SetEffect(
    const AssetHandle<ParticleEffectAsset> &effect) {
  if (!effect.IsValid()) {
    Fatal("ParticleBatchComponent::SetEffect: invalid effect");
  }
  m_effect = effect;
  SetZOrder(effect->GetValue().ZOrder);
}

void zorynth::ParticleBatchComponent::Emit(sf::Vector2f position,
                                           sf::Vector2f direction) {
  if (!m_effect.IsValid()) {
    Fatal("ParticleBatchComponent::Emit: no effect set");
  }
  const ParticleEffect &effect = m_effect->GetValue();
  const sf::Angle base =
      direction == sf::Vector2f{} ? sf::Angle::Zero : direction.angle();
  for (int index = 0; index < effect.Count; index++) {
    const sf::Angle angle =
        base + effect.Spread * (SpreadFraction(index) - 0.5f);
    const float speed =
        effect.Speed *
        (MinSpeedRatio +
         (1.f - MinSpeedRatio) * SpreadFraction(index + effect.Count));
    WriteParticle(position + ComputeEmitOffset(), sf::Vector2f(speed, angle),
                  PickColorIndex());
  }
  m_lastEmitTime = m_time;
  ExtendBounds(position);
}

sf::Vector2f zorynth::ParticleBatchComponent::ComputeEmitOffset() const {
  const float radius = m_effect->GetValue().EmitRadius;
  if (radius <= 0.f) {
    return {};
  }
  const float distance =
      radius * std::sqrt(SpreadFraction(m_nextParticle * 2 + 1));
  const sf::Angle angle =
      sf::degrees(360.f * SpreadFraction(m_nextParticle * 3 + 2));
  return sf::Vector2f(distance, angle);
}

int zorynth::ParticleBatchComponent::PickColorIndex() const {
  const int colorCount = m_effect->GetValue().ColorCount;
  if (colorCount == 0) {
    return 0;
  }
  const int index = static_cast<int>(SpreadFraction(m_nextParticle * 5 + 3) *
                                     static_cast<float>(colorCount));
  return index < colorCount ? index : colorCount - 1;
}

void zorynth::ParticleBatchComponent::WriteParticle(sf::Vector2f position,
                                                    sf::Vector2f velocity,
                                                    int colorIndex) {
  const float halfSize = m_effect->GetValue().Size * 0.5f;
  const sf::Vector2f corners[VerticesPerParticle] = {
      {-halfSize, -halfSize}, {halfSize, -halfSize}, {halfSize, halfSize},
      {halfSize, halfSize},   {-halfSize, halfSize}, {-halfSize, -halfSize}};
  const sf::Color birthTime = EncodeBirthTimeAndColor(m_time, colorIndex);
  const int firstVertex = m_nextParticle * VerticesPerParticle;
  for (int corner = 0; corner < VerticesPerParticle; corner++) {
    sf::Vertex &vertex = m_vertices[firstVertex + corner];
    vertex.position = position + corners[corner];
    vertex.color = birthTime;
    vertex.texCoords = velocity;
  }
  MarkDirty(firstVertex, firstVertex + VerticesPerParticle);
  m_nextParticle = (m_nextParticle + 1) % MaxParticles;
}

void zorynth::ParticleBatchComponent::ExtendBounds(sf::Vector2f position) {
  const ParticleEffect &effect = m_effect->GetValue();
  const float reach = effect.Speed * effect.Lifetime.asSeconds() + effect.Size;
  const sf::FloatRect area(position - sf::Vector2f(reach, reach),
                           sf::Vector2f(reach, reach) * 2.f);
  if (!m_hasBounds) {
    m_bounds = area;
    m_hasBounds = true;
    return;
  }
  const sf::Vector2f minimum(std::fmin(m_bounds.position.x, area.position.x),
                             std::fmin(m_bounds.position.y, area.position.y));
  const sf::Vector2f maximum(std::fmax(m_bounds.position.x + m_bounds.size.x,
                                       area.position.x + area.size.x),
                             std::fmax(m_bounds.position.y + m_bounds.size.y,
                                       area.position.y + area.size.y));
  m_bounds = sf::FloatRect(minimum, maximum - minimum);
}

void zorynth::ParticleBatchComponent::MarkDirty(int firstVertex,
                                                int endVertex) {
  if (firstVertex < m_dirtyFirstVertex) {
    m_dirtyFirstVertex = firstVertex;
  }
  if (endVertex > m_dirtyEndVertex) {
    m_dirtyEndVertex = endVertex;
  }
}

void zorynth::ParticleBatchComponent::UploadDirtyVertices() {
  if (m_dirtyFirstVertex >= m_dirtyEndVertex ||
      m_vertexBuffer.getVertexCount() == 0) {
    return;
  }
  if (!m_vertexBuffer.update(
          &m_vertices[m_dirtyFirstVertex],
          static_cast<std::size_t>(m_dirtyEndVertex - m_dirtyFirstVertex),
          static_cast<unsigned>(m_dirtyFirstVertex))) {
    Fatal("ParticleBatchComponent::UploadDirtyVertices: upload failed");
  }
  m_dirtyFirstVertex = MaxVertices;
  m_dirtyEndVertex = 0;
}

bool zorynth::ParticleBatchComponent::IsIdle() const {
  return !m_effect.IsValid() ||
         m_time - m_lastEmitTime > m_effect->GetValue().Lifetime;
}

void zorynth::ParticleBatchComponent::RewindWhenIdle() {
  if (m_time < RewindThreshold || !IsIdle()) {
    return;
  }
  for (int index = 0; index < MaxVertices; index++) {
    m_vertices[index] = sf::Vertex{};
  }
  MarkDirty(0, MaxVertices);
  m_time = sf::Time::Zero;
  m_lastEmitTime = sf::Time::Zero;
  m_nextParticle = 0;
  m_hasBounds = false;
  m_bounds = {};
}

void zorynth::ParticleBatchComponent::draw(sf::RenderTarget &target,
                                           sf::RenderStates states) const {
  if (!m_shader.IsValid() || !m_effect.IsValid() || IsIdle()) {
    return;
  }
  const ParticleEffect &effect = m_effect->GetValue();
  sf::Shader &shader = m_shader->GetShader();
  shader.setUniform("time", m_time.asSeconds());
  shader.setUniform("lifetime", effect.Lifetime.asSeconds());
  shader.setUniform("drag", effect.Drag);
  shader.setUniform("color", sf::Glsl::Vec4(effect.Color));
  sf::Glsl::Vec4 colors[ParticleEffect::MaxColors];
  for (int index = 0; index < ParticleEffect::MaxColors; index++) {
    colors[index] = sf::Glsl::Vec4(effect.Colors[index].Value);
  }
  shader.setUniformArray("colors", colors, ParticleEffect::MaxColors);
  shader.setUniform("colorCount", effect.ColorCount);
  shader.setUniform("jitter", effect.Jitter);
  shader.setUniform("jitterFrequency", effect.JitterFrequency);
  states.shader = &shader;
  RenderableComponent::draw(target, states);
}
