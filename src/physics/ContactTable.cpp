#include "physics/ContactTable.h"
#include "physics/PhysicsError.h"

namespace {
constexpr std::uint64_t FibonacciMultiplier = 0x9E3779B97F4A7C15ull;
constexpr int SlotBits = 32;
} // namespace

std::uint64_t zorynth::physics::ContactTable::MakeKey(std::uint32_t slotA,
                                                      std::uint32_t slotB) {
  const std::uint64_t low = slotA < slotB ? slotA : slotB;
  const std::uint64_t high = slotA < slotB ? slotB : slotA;
  return (high << SlotBits) | low;
}

void zorynth::physics::ContactTable::Clear() {
  for (std::size_t slot = 0; slot < SlotCount; slot++) {
    m_states[slot] = SlotState::Empty;
  }
  m_count = 0;
}

zorynth::physics::ContactRecord *
zorynth::physics::ContactTable::Find(std::uint64_t key) {
  std::size_t slot = HashKey(key);
  for (std::size_t probe = 0; probe < SlotCount; probe++) {
    if (m_states[slot] == SlotState::Empty) {
      return nullptr;
    }
    if (m_states[slot] == SlotState::Used && m_records[slot].Key == key) {
      return &m_records[slot];
    }
    slot = (slot + 1) % SlotCount;
  }
  return nullptr;
}

zorynth::physics::ContactRecord &
zorynth::physics::ContactTable::FindOrInsert(std::uint64_t key, bool &isNew) {
  ContactRecord *existing = Find(key);
  if (existing != nullptr) {
    isNew = false;
    return *existing;
  }
  if (m_count >= static_cast<int>(MaxContacts)) {
    ReportError("ContactTable::FindOrInsert: contact capacity exceeded");
  }
  std::size_t slot = HashKey(key);
  while (m_states[slot] == SlotState::Used) {
    slot = (slot + 1) % SlotCount;
  }
  m_states[slot] = SlotState::Used;
  m_records[slot] = ContactRecord{};
  m_records[slot].Key = key;
  m_count++;
  isNew = true;
  return m_records[slot];
}

void zorynth::physics::ContactTable::Remove(std::uint64_t key) {
  ContactRecord *record = Find(key);
  if (record == nullptr) {
    return;
  }
  const std::size_t slot = static_cast<std::size_t>(record - m_records);
  m_states[slot] = SlotState::Removed;
  m_count--;
}

std::size_t zorynth::physics::ContactTable::HashKey(std::uint64_t key) {
  return static_cast<std::size_t>((key * FibonacciMultiplier) >> SlotBits) %
         SlotCount;
}
