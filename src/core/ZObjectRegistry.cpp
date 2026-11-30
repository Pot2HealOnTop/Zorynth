#include "core/ZObjectRegistry.h"
#include "core/Fatal.h"
#include <utility>

namespace {
struct PendingConstruction {
  zorynth::ZObjectRegistry *Registry = nullptr;
  zorynth::ZObjectId Id{};
};

thread_local PendingConstruction s_pending{};
} // namespace

zorynth::ZObjectRegistry::ZObjectRegistry() {
  for (std::size_t index = 0; index + 1 < MaxObjects; index++) {
    m_slots[index].NextFree = static_cast<std::uint32_t>(index + 1);
  }
}

zorynth::ZObjectRegistry::~ZObjectRegistry() {
  for (std::size_t index = 0; index < MaxObjects; index++) {
    if (m_slots[index].Instance) {
      Destroy({static_cast<std::uint32_t>(index), m_slots[index].Generation});
    }
  }
}

zorynth::ZObjectId zorynth::ZObjectRegistry::Reserve() {
  if (m_firstFree == ZObjectId::InvalidIndex) {
    Fatal("ZObjectRegistry::Reserve: capacity exceeded");
  }
  if (s_pending.Registry != nullptr) {
    Fatal("ZObjectRegistry::Reserve: previous reservation never constructed");
  }
  const std::uint32_t index = m_firstFree;
  Slot &slot = m_slots[index];
  m_firstFree = slot.NextFree;
  slot.NextFree = ZObjectId::InvalidIndex;
  slot.IsReserved = true;

  const ZObjectId id{index, slot.Generation};
  s_pending = {this, id};
  return id;
}

void zorynth::ZObjectRegistry::CancelReservation(ZObjectId id) {
  if (s_pending.Registry == this && s_pending.Id == id) {
    s_pending = {};
  }
  if (id.Index >= MaxObjects || !m_slots[id.Index].IsReserved ||
      m_slots[id.Index].Generation != id.Generation) {
    Fatal("ZObjectRegistry::CancelReservation: unknown reservation");
  }
  Slot &slot = m_slots[id.Index];
  slot.IsReserved = false;
  slot.Generation++;
  slot.NextFree = m_firstFree;
  m_firstFree = id.Index;
}

void zorynth::ZObjectRegistry::AdoptPending(ZObject &object) {
  if (s_pending.Registry == nullptr) {
    return;
  }
  object.m_registry = s_pending.Registry;
  object.m_id = s_pending.Id;
  s_pending = {};
}

void zorynth::ZObjectRegistry::Insert(std::unique_ptr<ZObject> object) {
  if (object == nullptr || object->m_registry != this) {
    Fatal("ZObjectRegistry::Insert: object was not reserved in this registry");
  }
  const ZObjectId id = object->m_id;
  Slot &slot = m_slots[id.Index];
  if (!slot.IsReserved || slot.Generation != id.Generation) {
    Fatal("ZObjectRegistry::Insert: reservation mismatch");
  }
  slot.IsReserved = false;
  slot.Instance = std::move(object);
  m_count++;
}

void zorynth::ZObjectRegistry::Destroy(ZObjectId id) {
  if (Resolve(id) == nullptr) {
    return;
  }
  Slot &slot = m_slots[id.Index];
  std::unique_ptr<ZObject> instance = std::move(slot.Instance);
  slot.Generation++;
  slot.NextFree = m_firstFree;
  m_firstFree = id.Index;
  m_count--;
  instance.reset();
}

zorynth::ZObject *zorynth::ZObjectRegistry::Resolve(ZObjectId id) const {
  if (id.Index >= MaxObjects) {
    return nullptr;
  }
  const Slot &slot = m_slots[id.Index];
  if (slot.Generation != id.Generation) {
    return nullptr;
  }
  return slot.Instance.get();
}
