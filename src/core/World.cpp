#include "core/World.h"
#include "assets/EntityAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "core/IEntityPool.h"
#include "core/InputManager.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <utility>

namespace {
std::size_t FindEntity(const zorynth::OwningHandle<zorynth::Entity> *entities,
                       std::size_t count,
                       const zorynth::Handle<const zorynth::Entity> &entity) {
  for (std::size_t index = 0; index < count; index++) {
    if (entities[index].GetHandle() == entity) {
      return index;
    }
  }
  return count;
}

zorynth::OwningHandle<zorynth::Entity>
TakeEntity(zorynth::OwningHandle<zorynth::Entity> *entities, std::size_t &count,
           std::size_t index) {
  zorynth::OwningHandle<zorynth::Entity> taken = std::move(entities[index]);
  for (std::size_t i = index + 1; i < count; i++) {
    entities[i - 1] = std::move(entities[i]);
  }
  count--;
  return taken;
}
} // namespace

zorynth::Handle<zorynth::Entity> zorynth::World::Spawn() {
  if (m_pendingSpawnCount >= MaxPendingSpawn) {
    Fatal("World::Spawn: pending spawn capacity exceeded");
  }
  OwningHandle<Entity> entity = OwningHandle<Entity>::Create(m_registry, *this);
  const Handle<Entity> handle = entity.GetHandle();
  m_pendingSpawn[m_pendingSpawnCount] = std::move(entity);
  m_pendingSpawnCount++;
  return handle;
}

zorynth::Handle<zorynth::Entity>
zorynth::World::Spawn(const AssetHandle<EntityAsset> &asset) {
  if (!asset.IsValid()) {
    Fatal("World::Spawn: invalid entity asset");
  }
  return asset->Spawn(*this, m_assets);
}

void zorynth::World::Initialize(GameContext &context) { FlushSpawn(context); }

void zorynth::World::Update(GameContext &context) {
#ifdef ZORYNTH_DEBUG
  if (context.Input.GetDebugActionMap()
          .ToggleDebugPhysics.IsPressedThisFrame()) {
    m_physics.SetDebugDrawEnabled(!m_physics.IsDebugDrawEnabled());
  }
#endif
  if (m_isPaused) {
    return;
  }
  for (std::size_t index = 0; index < m_entityCount; index++) {
    Entity &entity = m_entities[index].Get();
    if (!entity.m_isPendingDestroy && !entity.m_isSleeping) {
      entity.Update(context);
    }
  }
  m_physics.Step(context.ElapsedTime);
  m_physics.DispatchEvents();
  FlushDestroy(context);
  FlushSpawn(context);
  m_cameras.Update(context.ElapsedTime);
}

void zorynth::World::Render(sf::RenderTarget &target) {
  Render(target,
         m_cameras.GetCamera().MakeView(sf::Vector2f(target.getSize())));
}

void zorynth::World::Render(sf::RenderTarget &target, const sf::View &view) {
  target.setView(view);
  m_renderer.Render(target);
#ifdef ZORYNTH_DEBUG
  if (m_physics.IsDebugDrawEnabled()) {
    m_physics.DrawDebug(target);
    for (std::size_t index = 0; index < m_entityCount; index++) {
      m_entities[index].Get().DrawDebug(target);
    }
  }
#endif
}

void zorynth::World::CleanUp(GameContext &context) {
  for (std::size_t index = 0; index < m_entityCount; index++) {
    m_entities[index].Get().CleanUp(context);
  }
  for (std::size_t index = 0; index < m_entityCount; index++) {
    m_entities[index].Reset();
  }
  for (std::size_t index = 0; index < m_pendingSpawnCount; index++) {
    m_pendingSpawn[index].Reset();
  }
  m_entityCount = 0;
  m_pendingSpawnCount = 0;
  for (std::size_t index = 0; index < m_pendingDestroyCount; index++) {
    m_pendingDestroy[index].Reset();
  }
  m_pendingDestroyCount = 0;
}

void zorynth::World::Destroy(Handle<Entity> entity) {
  if (!entity.IsValid() || entity.Get().m_isPendingDestroy) {
    return;
  }
  if (m_pendingDestroyCount >= MaxPendingDestroy) {
    Fatal("World::Destroy: pending destroy capacity exceeded");
  }
  entity.Get().m_isPendingDestroy = true;
  m_pendingDestroy[m_pendingDestroyCount] = entity;
  m_pendingDestroyCount++;
}

bool zorynth::World::IsPendingDestroy(Handle<const Entity> entity) const {
  return entity.IsValid() && entity.Get().m_isPendingDestroy;
}

zorynth::Handle<zorynth::Entity> zorynth::World::GetEntity(std::size_t index) {
  if (index >= m_entityCount) {
    Fatal("World::GetEntity: index out of range");
  }
  return m_entities[index].GetHandle();
}

void zorynth::World::FlushDestroy(GameContext &context) {
  OwningHandle<Entity> graveyard[MaxPendingDestroy]{};
  std::size_t graveyardCount = 0;

  for (std::size_t i = 0; i < m_pendingDestroyCount; i++) {
    const Handle<Entity> entity = m_pendingDestroy[i];
    m_pendingDestroy[i].Reset();
    if (!entity.IsValid()) {
      continue;
    }

    std::size_t spawnIndex =
        FindEntity(m_pendingSpawn, m_pendingSpawnCount, entity);
    if (spawnIndex < m_pendingSpawnCount) {
      graveyard[graveyardCount] =
          TakeEntity(m_pendingSpawn, m_pendingSpawnCount, spawnIndex);
      graveyardCount++;
      continue;
    }

    std::size_t entityIndex = FindEntity(m_entities, m_entityCount, entity);
    if (entityIndex < m_entityCount && ReturnToPool(entity, context)) {
      continue;
    }
    if (entityIndex < m_entityCount) {
      graveyard[graveyardCount] =
          TakeEntity(m_entities, m_entityCount, entityIndex);
      graveyardCount++;
      entity.Get().CleanUp(context);
    }
  }

  m_pendingDestroyCount = 0;
}

bool zorynth::World::ReturnToPool(Handle<Entity> entity, GameContext &context) {
  const Handle<ZObject> owner = entity.Get().GetPool();
  IEntityPool *pool =
      owner.IsValid() ? dynamic_cast<IEntityPool *>(&owner.Get()) : nullptr;
  if (pool == nullptr) {
    return false;
  }
  entity.Get().Sleep(context);
  pool->OnEntityReturned(entity);
  return true;
}

void zorynth::World::FlushSpawn(GameContext &context) {
  std::size_t count = m_pendingSpawnCount;
  for (std::size_t index = 0; index < count; index++) {
    m_pendingSpawn[index].Get().Initialize(context);
    if (m_entityCount >= MaxEntities) {
      Fatal("World::FlushSpawn: entity capacity exceeded");
    }
    m_entities[m_entityCount] = std::move(m_pendingSpawn[index]);
    m_entityCount++;
  }
  for (std::size_t index = count; index < m_pendingSpawnCount; index++) {
    m_pendingSpawn[index - count] = std::move(m_pendingSpawn[index]);
  }
  m_pendingSpawnCount -= count;
}
