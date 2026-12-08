#include "core/Entity.h"
#include "core/Component.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "core/Fatal.h"

void zorynth::Entity::Initialize(const GameContext &context) {
  InitializePending(context);
}

void zorynth::Entity::Update(const GameContext &context) {
  FlushRemove(context);
  InitializePending(context);
  for (std::size_t index = 0; index < m_initializedCount; index++) {
    if (m_components[index].IsValid()) {
      m_components[index].Get().Update(context);
    }
  }
  FlushRemove(context);
  InitializePending(context);
}

#ifdef ZORYNTH_DEBUG
void zorynth::Entity::DrawDebug(sf::RenderTarget &target) const {
  for (std::size_t index = 0; index < m_initializedCount; index++) {
    if (m_components[index].IsValid()) {
      m_components[index].Get().DrawDebug(target);
    }
  }
}
#endif

void zorynth::Entity::CleanUp(const GameContext &context) {
  for (std::size_t index = m_initializedCount; index > 0; index--) {
    if (m_components[index - 1].IsValid()) {
      m_components[index - 1].Get().CleanUp(context);
    }
  }
  for (std::size_t index = 0; index < m_componentCount; index++) {
    m_components[index].Reset();
  }
  for (std::size_t index = 0; index < m_ownedCount; index++) {
    m_owned[index].Reset();
  }
  for (std::size_t index = 0; index < m_pendingRemoveCount; index++) {
    m_pendingRemove[index].Reset();
  }
  m_componentCount = 0;
  m_initializedCount = 0;
  m_ownedCount = 0;
  m_pendingRemoveCount = 0;
}

void zorynth::Entity::RemoveComponent(Handle<Component> component) {
  if (FindIndex(component) >= m_componentCount) {
    Fatal("Entity::RemoveComponent: component not registered");
  }
  if (FindOwnedIndex(component) >= m_ownedCount) {
    Fatal("Entity::RemoveComponent: component not added with AddComponent");
  }
  if (IsPendingRemove(component)) {
    return;
  }
  m_pendingRemove[m_pendingRemoveCount] = component;
  m_pendingRemoveCount++;
}

std::size_t zorynth::Entity::FindComponents(
    bool (*isInstance)(const Component &component),
    Handle<Component> (&found)[MaxComponents]) const {
  std::size_t foundCount = 0;
  for (std::size_t index = 0; index < m_componentCount; index++) {
    const Handle<Component> component = m_components[index];
    if (component.IsValid() && !IsPendingRemove(component) &&
        isInstance(component.Get())) {
      found[foundCount] = component;
      foundCount++;
    }
  }
  return foundCount;
}

bool zorynth::Entity::IsValid() const {
  return !m_isPendingDestroy && !m_isSleeping;
}

void zorynth::Entity::Sleep(const GameContext &context) {
  for (std::size_t index = m_initializedCount; index > 0; index--) {
    if (m_components[index - 1].IsValid()) {
      m_components[index - 1].Get().CleanUp(context);
    }
  }
  m_initializedCount = 0;
  m_isPendingDestroy = false;
  m_isSleeping = true;
}

void zorynth::Entity::Destroy() { m_world.Destroy(HandleOf(*this)); }

zorynth::ZObjectRegistry &zorynth::Entity::GetObjectRegistry() {
  return m_world.GetRegistry();
}

void zorynth::Entity::Register(Handle<Component> component) {
  if (!component.IsValid() || component.Get().GetOwner() != HandleOf(*this)) {
    Fatal("Entity::Register: component not owned by this entity");
  }
  if (m_componentCount >= MaxComponents) {
    Fatal("Entity::Register: component capacity exceeded");
  }
  if (FindIndex(component) < m_componentCount) {
    Fatal("Entity::Register: component already registered");
  }
  m_components[m_componentCount] = component;
  m_componentCount++;
}

void zorynth::Entity::InitializePending(const GameContext &context) {
  while (m_initializedCount < m_componentCount) {
    const Handle<Component> component = m_components[m_initializedCount];
    m_initializedCount++;
    if (component.IsValid()) {
      component.Get().Initialize(context);
    }
  }
}

void zorynth::Entity::FlushRemove(const GameContext &context) {
  for (std::size_t pending = 0; pending < m_pendingRemoveCount; pending++) {
    const Handle<Component> component = m_pendingRemove[pending];
    m_pendingRemove[pending].Reset();

    const std::size_t index = FindIndex(component);
    if (index < m_initializedCount) {
      component.Get().CleanUp(context);
      m_initializedCount--;
    }
    for (std::size_t next = index + 1; next < m_componentCount; next++) {
      m_components[next - 1] = m_components[next];
    }
    m_componentCount--;
    m_components[m_componentCount].Reset();

    const std::size_t owned = FindOwnedIndex(component);
    m_owned[owned].Reset();
    for (std::size_t next = owned + 1; next < m_ownedCount; next++) {
      m_owned[next - 1] = std::move(m_owned[next]);
    }
    m_ownedCount--;
  }
  m_pendingRemoveCount = 0;
}

std::size_t
zorynth::Entity::FindIndex(Handle<const Component> component) const {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    if (m_components[index] == component) {
      return index;
    }
  }
  return m_componentCount;
}

std::size_t
zorynth::Entity::FindOwnedIndex(Handle<const Component> component) const {
  for (std::size_t index = 0; index < m_ownedCount; index++) {
    if (m_owned[index].GetHandle() == component) {
      return index;
    }
  }
  return m_ownedCount;
}

bool zorynth::Entity::IsPendingRemove(
    Handle<const Component> component) const {
  for (std::size_t index = 0; index < m_pendingRemoveCount; index++) {
    if (m_pendingRemove[index] == component) {
      return true;
    }
  }
  return false;
}
