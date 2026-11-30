#ifndef __OBJECT_REGISTRY
#define __OBJECT_REGISTRY

#include "core/Object.h"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace zorynth {
class ObjectRegistry {
public:
  static constexpr std::size_t MaxObjects = 8192;

  ObjectRegistry();
  ObjectRegistry(const ObjectRegistry &) = delete;
  ObjectRegistry(ObjectRegistry &&) = delete;
  ObjectRegistry &operator=(const ObjectRegistry &) = delete;
  ObjectRegistry &operator=(ObjectRegistry &&) = delete;
  ~ObjectRegistry();

  ObjectId Reserve();
  void CancelReservation(ObjectId id);
  void Insert(std::unique_ptr<Object> object);
  void Destroy(ObjectId id);
  Object *Resolve(ObjectId id) const;
  std::size_t GetCount() const { return m_count; }

private:
  friend class Object;

  static void AdoptPending(Object &object);

  struct Slot {
    std::unique_ptr<Object> Instance;
    std::uint32_t Generation = 1;
    std::uint32_t NextFree = ObjectId::InvalidIndex;
    bool IsReserved = false;
  };

  Slot m_slots[MaxObjects]{};
  std::uint32_t m_firstFree = 0;
  std::size_t m_count = 0;
};
} // namespace zorynth

#endif // __OBJECT_REGISTRY
