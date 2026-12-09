#include "components/SlashTrailComponent.h"
#include "components/AttackComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

namespace {
REGISTER_COMPONENT(SlashTrailComponent);
} // namespace

zorynth::SlashTrailComponent::SlashTrailComponent(Handle<Entity> owner)
    : RenderableComponent(owner), m_vertices(sf::PrimitiveType::Triangles) {}

void zorynth::SlashTrailComponent::SetSlash(Handle<AttackComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("SlashTrailComponent::SetSlash: slash owned by another entity");
  }
  m_slash = slash;
}

void zorynth::SlashTrailComponent::Initialize_impl(const GameContext &) {
  m_retractElapsed = m_retractDuration;
}

void zorynth::SlashTrailComponent::Update(const GameContext &context) {
  m_vertices.clear();
  if (!m_slash.IsValid()) {
    return;
  }
  if (m_slash.Get().IsAttacking()) {
    m_retractElapsed = sf::Time::Zero;
    Rebuild(0.f);
    return;
  }
  if (m_retractElapsed >= m_retractDuration) {
    return;
  }
  m_retractElapsed += context.ElapsedTime;
  if (m_retractElapsed < m_retractDuration) {
    Rebuild(m_retractElapsed / m_retractDuration);
  }
}

void zorynth::SlashTrailComponent::CleanUp_impl(const GameContext &) {
  m_vertices.clear();
}

void zorynth::SlashTrailComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  Handle<AttackComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
  visitor.Field("centered_on_parent", m_isCenteredOnParent);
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
  sf::Time retractDuration = m_retractDuration;
  visitor.Field("retract_duration", retractDuration);
  SetRetractDuration(retractDuration);
}

zorynth::Handle<const zorynth::Transform>
zorynth::SlashTrailComponent::GetDrawTransform() const {
  const Handle<const Transform> transform = GetTransform();
  if (m_isCenteredOnParent && transform.IsValid()) {
    return transform.Get().GetParent();
  }
  return transform;
}

void zorynth::SlashTrailComponent::SetLength(sf::Angle length) {
  if (length <= sf::Angle::Zero) {
    Fatal("SlashTrailComponent::SetLength: length must be positive");
  }
  m_length = length;
}

void zorynth::SlashTrailComponent::SetRetractDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("SlashTrailComponent::SetRetractDuration: duration must be positive");
  }
  m_retractDuration = duration;
}

void zorynth::SlashTrailComponent::Rebuild(float retract) {
  const AttackComponent &slash = m_slash.Get();
  const sf::Angle swept = slash.GetSweptArc();
  sf::Angle tail = swept > m_length ? swept - m_length : sf::Angle::Zero;
  tail += (swept - tail) * retract;
  m_arc.Build(m_vertices, slash.GetStartAngle() + tail, swept - tail);
}
