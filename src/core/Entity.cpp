#include "Entity.h"
#include "Component.h"
#include "GameContext.h"
#include <cassert>

void zorynth::Entity::Initialize(const GameContext &context) {
  // Registration happens in Initialize_impl, so it must run first.
  RegisterComponents();
  for (Component *component : m_components) {
    component->Initialize(context);
  }
  Initialize_impl(context);
}

void zorynth::Entity::Update(const GameContext &context) {
  for (Component *component : m_components) {
    component->Update(context);
  }
  Update_impl(context);
}

void zorynth::Entity::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  // Reverse order: a component may depend on one registered before it.
  for (int index = m_components.size(); index >= 0; index--) {
    m_components[index]->CleanUp(context);
  }

  m_components.clear();
}

void zorynth::Entity::RegisterComponents() {}

void zorynth::Entity::Register(Component &component) {
  int size = m_components.size();
  for (int index = 0; index < size; index++) {
    assert(&component != m_components[index] && "Component already registered");
  }
  m_components.push_back(&component);
}
