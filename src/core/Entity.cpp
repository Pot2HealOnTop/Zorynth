#include "Entity.h"
#include "Component.h"
#include "GameContext.h"
#include "World.h"
#include <cassert>

void zorynth::Entity::Initialize(const GameContext &context) {
  // Components must be registered before being initialized.
  RegisterComponents();
  for (Component &component : m_components) {
    component.Initialize(context);
  }
  Initialize_impl(context);
}

void zorynth::Entity::Update(const GameContext &context) {
  for (Component &component : m_components) {
    component.Update(context);
  }
  Update_impl(context);
}

void zorynth::Entity::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  // Reverse order: a component may depend on one registered before it.
  for (std::size_t index = m_components.size(); index > 0; index--) {
    m_components[index - 1].get().CleanUp(context);
  }

  m_components.clear();
}

bool zorynth::Entity::IsValid() const { return !m_isPendingDestroy; }

void zorynth::Entity::Destroy() { m_world.Destroy(*this); }

void zorynth::Entity::RegisterComponents() {}

void zorynth::Entity::Register(Component &component) {
  assert(&component.GetOwner() == this &&
         "Component registered on an entity that does not own it");
  std::size_t size = m_components.size();
  for (std::size_t index = 0; index < size; index++) {
    assert(&component != &m_components[index].get() &&
           "Component already registered");
  }
  m_components.push_back(component);
}
