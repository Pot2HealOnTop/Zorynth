#ifndef __IENTITY_POOL
#define __IENTITY_POOL

#include "core/Handle.h"

namespace zorynth {
class Entity;

class IEntityPool {
public:
  virtual ~IEntityPool() = default;

  virtual void OnEntityReturned(Handle<Entity> entity) = 0;
};
} // namespace zorynth

#endif // __IENTITY_POOL
