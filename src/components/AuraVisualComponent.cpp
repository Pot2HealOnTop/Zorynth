#include "components/AuraVisualComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Shader.hpp>

REGISTER_COMPONENT(AuraVisualComponent);

zorynth::AuraVisualComponent::AuraVisualComponent(Handle<Entity> owner)
    : RenderableComponent(owner) {
  RebuildQuad();
}

void zorynth::AuraVisualComponent::Initialize_impl(const GameContext &) {
  if (!m_shader.IsValid()) {
    Fatal("AuraVisualComponent::Initialize_impl: no shader to draw with");
  }
  m_time = sf::Time::Zero;
}

void zorynth::AuraVisualComponent::Update(const GameContext &context) {
  m_time += context.ElapsedTime;
}

void zorynth::AuraVisualComponent::CleanUp_impl(const GameContext &) {}

void zorynth::AuraVisualComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  visitor.Field("shader", m_shader);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  visitor.Field("color", m_color);
  float pulseSpeed = m_pulseSpeed;
  visitor.Field("pulse_speed", pulseSpeed);
  SetPulseSpeed(pulseSpeed);
  float noise = m_noise;
  visitor.Field("noise", noise);
  SetNoise(noise);
  float pixelSize = m_pixelSize;
  visitor.Field("pixel_size", pixelSize);
  SetPixelSize(pixelSize);
}

void zorynth::AuraVisualComponent::SetRadius(float radius) {
  if (radius <= 0.f) {
    Fatal("AuraVisualComponent::SetRadius: radius must be positive");
  }
  m_radius = radius;
  RebuildQuad();
}

void zorynth::AuraVisualComponent::SetPulseSpeed(float pulseSpeed) {
  if (pulseSpeed < 0.f) {
    Fatal("AuraVisualComponent::SetPulseSpeed: negative pulse speed");
  }
  m_pulseSpeed = pulseSpeed;
}

void zorynth::AuraVisualComponent::SetNoise(float noise) {
  if (noise < 0.f || noise > 1.f) {
    Fatal("AuraVisualComponent::SetNoise: noise must be in [0, 1]");
  }
  m_noise = noise;
}

void zorynth::AuraVisualComponent::SetPixelSize(float pixelSize) {
  if (pixelSize <= 0.f) {
    Fatal("AuraVisualComponent::SetPixelSize: pixel size must be positive");
  }
  m_pixelSize = pixelSize;
}

void zorynth::AuraVisualComponent::draw(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (!m_shader.IsValid()) {
    return;
  }
  sf::Shader &shader = m_shader->GetShader();
  shader.setUniform("time", m_time.asSeconds());
  shader.setUniform("color", sf::Glsl::Vec4(m_color));
  shader.setUniform("pulseSpeed", m_pulseSpeed);
  shader.setUniform("noiseAmount", m_noise);
  shader.setUniform("cellCount", m_radius / m_pixelSize);
  states.shader = &shader;
  RenderableComponent::draw(target, states);
}

void zorynth::AuraVisualComponent::RebuildQuad() {
  const sf::Vector2f corners[4] = {
      {-1.f, -1.f}, {1.f, -1.f}, {-1.f, 1.f}, {1.f, 1.f}};
  for (int index = 0; index < 4; index++) {
    sf::Vertex &vertex = m_quad[static_cast<std::size_t>(index)];
    vertex.position = corners[index] * m_radius;
    vertex.texCoords = corners[index];
    vertex.color = sf::Color::White;
  }
}
