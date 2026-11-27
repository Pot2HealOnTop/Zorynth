#include "Entity.h"
#include "Component.h"
#include "GameContext.h"
#include "World.h"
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
  for (std::size_t index = m_components.size(); index > 0; index--) {
    m_components[index - 1]->CleanUp(context);
  }

  m_components.clear();
}

bool zorynth::Entity::IsValid() const { return m_isPendingDestroy; }

void zorynth::Entity::Destroy() {
  std::shared_ptr<World> world = m_world.lock();
  if (world) {
    world->Destroy(*this);
  }
}

void zorynth::Entity::RegisterComponents() {}

void zorynth::Entity::Register(Component &component) {
  std::size_t size = m_components.size();
  for (std::size_t index = 0; index < size; index++) {
    assert(&component != m_components[index] && "Component already registered");
  }
  m_components.push_back(&component);
}
