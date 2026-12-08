#include "components/StatModifierComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(StatModifierComponent);

zorynth::StatModifierComponent::StatModifierComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::StatModifierComponent::Initialize(const GameContext &) {
  m_stats.Reset();
  m_modifier = StatsComponent::NoModifier;
}

void zorynth::StatModifierComponent::Update(const GameContext &) {
  if (IsApplied()) {
    return;
  }
  m_stats = StatsComponent::FindAbove(GetOwner().Get());
  if (m_stats.IsValid()) {
    m_modifier = m_stats.Get().AddModifier(m_stat, m_add, m_multiply);
  }
}

void zorynth::StatModifierComponent::CleanUp(const GameContext &) {
  RemoveFromStats();
}

void zorynth::StatModifierComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("stat", m_stat, StatNames);
  visitor.Field("add", m_add);
  float multiply = m_multiply;
  visitor.Field("multiply", multiply);
  SetMultiply(multiply);
}

void zorynth::StatModifierComponent::SetMultiply(float multiply) {
  if (multiply < 0.f) {
    Fatal("StatModifierComponent::SetMultiply: multiply must not be "
          "negative");
  }
  m_multiply = multiply;
}

void zorynth::StatModifierComponent::RemoveFromStats() {
  if (IsApplied() && m_stats.IsValid()) {
    m_stats.Get().RemoveModifier(m_modifier);
  }
  m_stats.Reset();
  m_modifier = StatsComponent::NoModifier;
}
