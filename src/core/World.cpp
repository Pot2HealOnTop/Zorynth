#include "core/World.h"
#include "core/GameContext.h"

namespace {
std::size_t FindEntity(const std::unique_ptr<zorynth::Entity> *entities,
                       std::size_t count, const zorynth::Entity &entity) {
  for (std::size_t index = 0; index < count; index++) {
    if (entities[index].get() == &entity) {
      return index;
    }
  }
  return count;
}

std::unique_ptr<zorynth::Entity>
TakeEntity(std::unique_ptr<zorynth::Entity> *entities, std::size_t &count,
           std::size_t index) {
  std::unique_ptr<zorynth::Entity> taken = std::move(entities[index]);
  for (std::size_t i = index + 1; i < count; i++) {
    entities[i - 1] = std::move(entities[i]);
  }
  count--;
  return taken;
}
} // namespace

void zorynth::World::Initialize(GameContext &context) { FlushSpawn(context); }

void zorynth::World::Update(GameContext &context) {
  for (std::size_t index = 0; index < m_entityCount; index++) {
    Entity &entity = *m_entities[index];
    if (!IsPendingDestroy(entity)) {
      entity.Update(context);
    }
  }
  FlushDestroy(context);
  FlushSpawn(context);
}

void zorynth::World::Render(sf::RenderTarget &target) const {
  for (std::size_t index = 0; index < m_entityCount; index++) {
    m_entities[index]->Render(target);
  }
}

void zorynth::World::CleanUp(GameContext &context) {
  for (std::size_t index = 0; index < m_entityCount; index++) {
    m_entities[index]->CleanUp(context);
  }
  for (std::size_t index = 0; index < m_entityCount; index++) {
    m_entities[index].reset();
  }
  for (std::size_t index = 0; index < m_pendingSpawnCount; index++) {
    m_pendingSpawn[index].reset();
  }
  m_entityCount = 0;
  m_pendingSpawnCount = 0;
  m_pendingDestroyCount = 0;
}

void zorynth::World::Destroy(Entity &entity) {
  if (!IsPendingDestroy(entity)) {
    assert(m_pendingDestroyCount < MaxPendingDestroy &&
           "World::Destroy: pending destroy capacity exceeded");
    entity.m_isPendingDestroy = true;
    m_pendingDestroy[m_pendingDestroyCount] = &entity;
    m_pendingDestroyCount++;
  }
}

bool zorynth::World::IsPendingDestroy(const Entity &entity) const {
  return entity.m_isPendingDestroy;
}

void zorynth::World::FlushDestroy(GameContext &context) {
  std::unique_ptr<Entity> graveyard[MaxPendingDestroy]{};
  std::size_t graveyardCount = 0;

  for (std::size_t i = 0; i < m_pendingDestroyCount; i++) {
    Entity &entity = *m_pendingDestroy[i];

    std::size_t spawnIndex =
        FindEntity(m_pendingSpawn, m_pendingSpawnCount, entity);
    if (spawnIndex < m_pendingSpawnCount) {
      graveyard[graveyardCount] =
          TakeEntity(m_pendingSpawn, m_pendingSpawnCount, spawnIndex);
      graveyardCount++;
      continue;
    }

    std::size_t entityIndex = FindEntity(m_entities, m_entityCount, entity);
    if (entityIndex < m_entityCount) {
      graveyard[graveyardCount] =
          TakeEntity(m_entities, m_entityCount, entityIndex);
      graveyardCount++;
      entity.CleanUp(context);
    }
  }

  m_pendingDestroyCount = 0;
}

void zorynth::World::FlushSpawn(GameContext &context) {
  std::size_t count = m_pendingSpawnCount;
  for (std::size_t index = 0; index < count; index++) {
    m_pendingSpawn[index]->Initialize(context);
    assert(m_entityCount < MaxEntities &&
           "World::FlushSpawn: entity capacity exceeded");
    m_entities[m_entityCount] = std::move(m_pendingSpawn[index]);
    m_entityCount++;
  }
  for (std::size_t index = count; index < m_pendingSpawnCount; index++) {
    m_pendingSpawn[index - count] = std::move(m_pendingSpawn[index]);
  }
  m_pendingSpawnCount -= count;
}
