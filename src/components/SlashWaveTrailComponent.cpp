#include "components/SlashWaveTrailComponent.h"
#include "components/SlashWaveComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(SlashWaveTrailComponent);

zorynth::SlashWaveTrailComponent::SlashWaveTrailComponent(Handle<Entity> owner)
    : RenderableComponent(owner), m_vertices(sf::PrimitiveType::Triangles) {}

void zorynth::SlashWaveTrailComponent::Initialize_impl(const GameContext &) {
  if (!m_wave.IsValid()) {
    Fatal("SlashWaveTrailComponent::Initialize: no wave to draw");
  }
}

void zorynth::SlashWaveTrailComponent::Update(const GameContext &) {
  m_vertices.clear();
  if (!m_wave.IsValid()) {
    return;
  }
  const sf::Angle aim = m_wave.Get().GetDirection().angle();
  m_arc.Build(m_vertices, aim - m_length / 2.f, m_length);
}

void zorynth::SlashWaveTrailComponent::CleanUp_impl(const GameContext &) {
  m_vertices.clear();
}

void zorynth::SlashWaveTrailComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  Handle<SlashWaveComponent> wave = m_wave;
  visitor.Field("wave", wave);
  SetWave(wave);
  sf::Color color = GetColor();
  visitor.Field("color", color);
  SetColor(color);
  float innerRadius = GetInnerRadius();
  float outerRadius = GetOuterRadius();
  visitor.Field("inner_radius", innerRadius);
  visitor.Field("outer_radius", outerRadius);
  SetRadii(innerRadius, outerRadius);
  float texelSize = GetTexelSize();
  visitor.Field("texel_size", texelSize);
  SetTexelSize(texelSize);
  sf::Angle length = m_length;
  visitor.Field("length", length);
  SetLength(length);
}

void zorynth::SlashWaveTrailComponent::SetWave(
    Handle<SlashWaveComponent> wave) {
  if (wave.IsValid() && wave.Get().GetOwner() != GetOwner()) {
    Fatal("SlashWaveTrailComponent::SetWave: wave owned by another entity");
  }
  m_wave = wave;
}

void zorynth::SlashWaveTrailComponent::SetLength(sf::Angle length) {
  if (length <= sf::Angle::Zero) {
    Fatal("SlashWaveTrailComponent::SetLength: length must be positive");
  }
  m_length = length;
}
