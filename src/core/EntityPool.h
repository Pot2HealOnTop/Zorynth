#ifndef __ENTITY_POOL
#define __ENTITY_POOL

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Handle.h"

namespace zorynth {
class Entity;
class World;
class ZObject;

class EntityPool {
public:
  static constexpr int MaxEntities = 128;

  Handle<Entity> Acquire(World &world, const AssetHandle<EntityAsset> &asset,
                         Handle<ZObject> owner);
  void Return(Handle<Entity> entity);
  void Clear();
  void DestroyActive();
  int GetActiveCount() const { return m_activeCount; }
  int GetCount() const { return m_count; }

private:
  struct Entry {
    Handle<Entity> PooledEntity;
    AssetHandle<EntityAsset> Asset;
    bool IsActive = false;
  };

  int FindSleeping(const AssetHandle<EntityAsset> &asset) const;
  int FindEntry(Handle<Entity> entity) const;

  Entry m_entries[MaxEntities]{};
  int m_count = 0;
  int m_activeCount = 0;
};
} // namespace zorynth

#endif // __ENTITY_POOL
