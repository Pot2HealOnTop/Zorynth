#include "core/EntityPool.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/World.h"

zorynth::Handle<zorynth::Entity>
zorynth::EntityPool::Acquire(World &world,
                             const AssetHandle<EntityAsset> &asset,
                             Handle<ZObject> owner) {
  if (!asset.IsValid()) {
    Fatal("EntityPool::Acquire: no entity asset");
  }
  const int sleeping = FindSleeping(asset);
  if (sleeping >= 0) {
    Entry &entry = m_entries[sleeping];
    entry.PooledEntity.Get().Wake();
    asset->ApplyTo(entry.PooledEntity, world.GetAssets());
    entry.IsActive = true;
    m_activeCount++;
    return entry.PooledEntity;
  }
  if (m_count >= MaxEntities) {
    Fatal("EntityPool::Acquire: pool capacity exceeded");
  }
  const Handle<Entity> entity = world.Spawn(asset);
  entity.Get().SetPool(owner);
  m_entries[m_count] = {entity, asset, true};
  m_count++;
  m_activeCount++;
  return entity;
}

void zorynth::EntityPool::Return(Handle<Entity> entity) {
  const int index = FindEntry(entity);
  if (index < 0 || !m_entries[index].IsActive) {
    Fatal("EntityPool::Return: entity is not active in this pool");
  }
  m_entries[index].IsActive = false;
  m_activeCount--;
}

void zorynth::EntityPool::DestroyActive() {
  for (int index = 0; index < m_count; index++) {
    const Entry &entry = m_entries[index];
    if (entry.IsActive && entry.PooledEntity.IsValid()) {
      entry.PooledEntity.Get().Destroy();
    }
  }
}

void zorynth::EntityPool::Clear() {
  for (int index = 0; index < m_count; index++) {
    const Handle<Entity> entity = m_entries[index].PooledEntity;
    if (entity.IsValid()) {
      entity.Get().SetPool({});
      entity.Get().Destroy();
    }
    m_entries[index] = {};
  }
  m_count = 0;
  m_activeCount = 0;
}

int zorynth::EntityPool::FindSleeping(
    const AssetHandle<EntityAsset> &asset) const {
  for (int index = 0; index < m_count; index++) {
    const Entry &entry = m_entries[index];
    if (!entry.IsActive && entry.PooledEntity.IsValid() &&
        entry.Asset == asset) {
      return index;
    }
  }
  return -1;
}

int zorynth::EntityPool::FindEntry(Handle<Entity> entity) const {
  for (int index = 0; index < m_count; index++) {
    if (m_entries[index].PooledEntity == entity) {
      return index;
    }
  }
  return -1;
}
