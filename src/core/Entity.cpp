#include "core/Entity.h"
#include "components/Component.h"
#include "core/GameContext.h"
#include "core/World.h"
#include <cassert>

void zorynth::Entity::Initialize(const GameContext &context) {
  RegisterComponents();
  for (std::size_t index = 0; index < m_componentCount; index++) {
    m_components[index]->Initialize(context);
  }
  Initialize_impl(context);
}

void zorynth::Entity::Update(const GameContext &context) {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    m_components[index]->Update(context);
  }
  Update_impl(context);
}

void zorynth::Entity::Render(sf::RenderTarget &target) const {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    m_components[index]->Render(target);
  }
}

void zorynth::Entity::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  for (std::size_t index = m_componentCount; index > 0; index--) {
    m_components[index - 1]->CleanUp(context);
  }
  m_componentCount = 0;
}

bool zorynth::Entity::IsValid() const { return !m_isPendingDestroy; }

void zorynth::Entity::Destroy() { m_world.Destroy(*this); }

void zorynth::Entity::RegisterComponents() {}

void zorynth::Entity::Register(Component &component) {
  assert(&component.GetOwner() == this &&
         "Component registered on an entity that does not own it");
  assert(m_componentCount < MaxComponents &&
         "Entity::Register: component capacity exceeded");
  for (std::size_t index = 0; index < m_componentCount; index++) {
    assert(&component != m_components[index] &&
           "Component already registered");
  }
  m_components[m_componentCount] = &component;
  m_componentCount++;
}
