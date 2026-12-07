#ifndef __ENTITY_DIRECTORY
#define __ENTITY_DIRECTORY

#include "core/Handle.h"
#include <string_view>

namespace zorynth {
class Entity;

class EntityDirectory {
public:
  static constexpr int MaxEntries = 256;

  void Add(std::string_view id, Handle<Entity> entity);
  Handle<Entity> Find(std::string_view id) const;
  int GetCount() const { return m_count; }
  std::string_view GetId(int index) const;
  Handle<Entity> GetEntity(int index) const;

private:
  std::string_view m_ids[MaxEntries]{};
  Handle<Entity> m_entities[MaxEntries]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __ENTITY_DIRECTORY
