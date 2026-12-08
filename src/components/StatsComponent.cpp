#include "components/StatsComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"

REGISTER_COMPONENT(StatsComponent);

zorynth::StatsComponent::StatsComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::StatsComponent::Initialize(const GameContext &) {}

void zorynth::StatsComponent::Update(const GameContext &) {}

void zorynth::StatsComponent::CleanUp(const GameContext &) {}

void zorynth::StatsComponent::Describe(FieldVisitor &) {}

int zorynth::StatsComponent::AddModifier(Stat stat, float add, float multiply) {
  if (multiply < 0.f) {
    Fatal("StatsComponent::AddModifier: multiply must not be negative");
  }
  for (int index = 0; index < MaxModifiers; index++) {
    if (!m_modifiers[index].IsUsed) {
      m_modifiers[index] = {stat, add, multiply, true};
      m_revision++;
      return index;
    }
  }
  Fatal("StatsComponent::AddModifier: modifier capacity exceeded");
}

void zorynth::StatsComponent::RemoveModifier(int modifier) {
  if (modifier < 0 || modifier >= MaxModifiers ||
      !m_modifiers[modifier].IsUsed) {
    Fatal("StatsComponent::RemoveModifier: unknown modifier");
  }
  m_modifiers[modifier].IsUsed = false;
  m_revision++;
}

float zorynth::StatsComponent::Apply(Stat stat, float base) const {
  float add = 0.f;
  float multiply = 1.f;
  for (int index = 0; index < MaxModifiers; index++) {
    const Modifier &modifier = m_modifiers[index];
    if (modifier.IsUsed && modifier.ModifiedStat == stat) {
      add += modifier.Add;
      multiply *= modifier.Multiply;
    }
  }
  const float value = (base + add) * multiply;
  return value > 0.f ? value : 0.f;
}

zorynth::Handle<zorynth::StatsComponent>
zorynth::StatsComponent::FindAbove(Entity &entity) {
  Handle<Transform> transform = entity.GetComponent<Transform>();
  Handle<StatsComponent> stats = entity.GetComponent<StatsComponent>();
  while (!stats.IsValid() && transform.IsValid()) {
    transform = transform.Get().GetParent();
    if (transform.IsValid()) {
      stats = transform.Get().GetOwner().Get().GetComponent<StatsComponent>();
    }
  }
  return stats;
}
