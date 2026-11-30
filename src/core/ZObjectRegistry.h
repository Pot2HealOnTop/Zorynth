#ifndef __ZOBJECT_REGISTRY
#define __ZOBJECT_REGISTRY

#include "core/ZObject.h"
#include <cstddef>
#include <cstdint>
#include <memory>

namespace zorynth {
class ZObjectRegistry {
public:
  static constexpr std::size_t MaxObjects = 8192;

  ZObjectRegistry();
  ZObjectRegistry(const ZObjectRegistry &) = delete;
  ZObjectRegistry(ZObjectRegistry &&) = delete;
  ZObjectRegistry &operator=(const ZObjectRegistry &) = delete;
  ZObjectRegistry &operator=(ZObjectRegistry &&) = delete;
  ~ZObjectRegistry();

  ZObjectId Reserve();
  void CancelReservation(ZObjectId id);
  void Insert(std::unique_ptr<ZObject> object);
  void Destroy(ZObjectId id);
  ZObject *Resolve(ZObjectId id) const;
  std::size_t GetCount() const { return m_count; }

private:
  friend class ZObject;

  static void AdoptPending(ZObject &object);

  struct Slot {
    std::unique_ptr<ZObject> Instance;
    std::uint32_t Generation = 1;
    std::uint32_t NextFree = ZObjectId::InvalidIndex;
    bool IsReserved = false;
  };

  Slot m_slots[MaxObjects]{};
  std::uint32_t m_firstFree = 0;
  std::size_t m_count = 0;
};
} // namespace zorynth

#endif // __ZOBJECT_REGISTRY
