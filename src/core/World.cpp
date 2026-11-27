#include "World.h"
#include "GameContext.h"
#include <algorithm>

void zorynth::World::Initialize(GameContext &context) { FlushSpawn(context); }

void zorynth::World::Update(GameContext &context) {
  for (const auto &entity : m_entities) {
    if (!IsPendingDestroy(*entity)) {
      entity->Update(context);
    }
  }
  FlushDestroy(context);
  FlushSpawn(context);
}

void zorynth::World::CleanUp(GameContext &context) {
  for (const auto &entity : m_entities) {
    entity->CleanUp(context);
  }
  m_entities.clear();
  m_pendingSpawn.clear();
  m_pendingDestroy.clear();
}

void zorynth::World::Destroy(Entity &entity) {
  if (!IsPendingDestroy(entity)) {
    entity.m_isPendingDestroy = true;
    m_pendingDestroy.push_back(&entity);
  }
}

bool zorynth::World::IsPendingDestroy(const Entity &entity) const {
  return std::ranges::find(m_pendingDestroy, &entity) != m_pendingDestroy.end();
}

void zorynth::World::FlushDestroy(GameContext &context) {
  std::vector<std::unique_ptr<Entity>> graveyard{};

  for (std::size_t i = 0; i < m_pendingDestroy.size(); ++i) {
    Entity *entity = m_pendingDestroy[i];
    auto isTarget = [entity](const std::unique_ptr<Entity> &owned) {
      return owned.get() == entity;
    };

    if (auto it = std::ranges::find_if(m_pendingSpawn, isTarget);
        it != m_pendingSpawn.end()) {
      graveyard.push_back(std::move(*it));
      m_pendingSpawn.erase(it);
      continue;
    }

    if (auto it = std::ranges::find_if(m_entities, isTarget);
        it != m_entities.end()) {
      graveyard.push_back(std::move(*it));
      m_entities.erase(it);
      graveyard.back()->CleanUp(context);
    }
  }

  m_pendingDestroy.clear();
}

void zorynth::World::FlushSpawn(GameContext &context) {
  std::vector<std::unique_ptr<Entity>> toSpawn = std::move(m_pendingSpawn);
  m_pendingSpawn.clear();

  for (auto &entity : toSpawn) {
    entity->Initialize(context);
    m_entities.push_back(std::move(entity));
  }
}
