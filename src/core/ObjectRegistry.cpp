#include "core/ObjectRegistry.h"
#include "core/Fatal.h"
#include <utility>

namespace {
struct PendingConstruction {
  zorynth::ObjectRegistry *Registry = nullptr;
  zorynth::ObjectId Id{};
};

thread_local PendingConstruction s_pending{};
} // namespace

zorynth::ObjectRegistry::ObjectRegistry() {
  for (std::size_t index = 0; index + 1 < MaxObjects; index++) {
    m_slots[index].NextFree = static_cast<std::uint32_t>(index + 1);
  }
}

zorynth::ObjectRegistry::~ObjectRegistry() {
  for (std::size_t index = 0; index < MaxObjects; index++) {
    if (m_slots[index].Instance) {
      Destroy({static_cast<std::uint32_t>(index), m_slots[index].Generation});
    }
  }
}

zorynth::ObjectId zorynth::ObjectRegistry::Reserve() {
  if (m_firstFree == ObjectId::InvalidIndex) {
    Fatal("ObjectRegistry::Reserve: capacity exceeded");
  }
  if (s_pending.Registry != nullptr) {
    Fatal("ObjectRegistry::Reserve: previous reservation never constructed");
  }
  const std::uint32_t index = m_firstFree;
  Slot &slot = m_slots[index];
  m_firstFree = slot.NextFree;
  slot.NextFree = ObjectId::InvalidIndex;
  slot.IsReserved = true;

  const ObjectId id{index, slot.Generation};
  s_pending = {this, id};
  return id;
}

void zorynth::ObjectRegistry::CancelReservation(ObjectId id) {
  if (s_pending.Registry == this && s_pending.Id == id) {
    s_pending = {};
  }
  if (id.Index >= MaxObjects || !m_slots[id.Index].IsReserved ||
      m_slots[id.Index].Generation != id.Generation) {
    Fatal("ObjectRegistry::CancelReservation: unknown reservation");
  }
  Slot &slot = m_slots[id.Index];
  slot.IsReserved = false;
  slot.Generation++;
  slot.NextFree = m_firstFree;
  m_firstFree = id.Index;
}

void zorynth::ObjectRegistry::AdoptPending(Object &object) {
  if (s_pending.Registry == nullptr) {
    return;
  }
  object.m_registry = s_pending.Registry;
  object.m_id = s_pending.Id;
  s_pending = {};
}

void zorynth::ObjectRegistry::Insert(std::unique_ptr<Object> object) {
  if (object == nullptr || object->m_registry != this) {
    Fatal("ObjectRegistry::Insert: object was not reserved in this registry");
  }
  const ObjectId id = object->m_id;
  Slot &slot = m_slots[id.Index];
  if (!slot.IsReserved || slot.Generation != id.Generation) {
    Fatal("ObjectRegistry::Insert: reservation mismatch");
  }
  slot.IsReserved = false;
  slot.Instance = std::move(object);
  m_count++;
}

void zorynth::ObjectRegistry::Destroy(ObjectId id) {
  if (Resolve(id) == nullptr) {
    return;
  }
  Slot &slot = m_slots[id.Index];
  std::unique_ptr<Object> instance = std::move(slot.Instance);
  slot.Generation++;
  slot.NextFree = m_firstFree;
  m_firstFree = id.Index;
  m_count--;
  instance.reset();
}

zorynth::Object *zorynth::ObjectRegistry::Resolve(ObjectId id) const {
  if (id.Index >= MaxObjects) {
    return nullptr;
  }
  const Slot &slot = m_slots[id.Index];
  if (slot.Generation != id.Generation) {
    return nullptr;
  }
  return slot.Instance.get();
}
