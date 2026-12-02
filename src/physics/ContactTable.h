#ifndef __CONTACT_TABLE
#define __CONTACT_TABLE

#include "physics/CollisionChannel.h"
#include "physics/Geometry.h"
#include <cstddef>
#include <cstdint>

namespace zorynth::physics {
struct ContactRecord {
  std::uint64_t Key = 0;
  std::uint32_t SlotA = 0;
  std::uint32_t SlotB = 0;
  CollisionResponse Response = CollisionResponse::Ignore;
  bool IsReported = false;
  Manifold Contact{};
  sf::Vector2f RelativeVelocity{};
};

// Table de hachage à adressage ouvert (sondage linéaire) indexée par la clé
// de paire. Une suppression laisse une pierre tombale pour ne pas casser les
// chaînes de sondage ; Clear remet tout à zéro.
class ContactTable {
public:
  static constexpr std::size_t MaxContacts = 2048;
  static constexpr std::size_t SlotCount = MaxContacts * 2;

  ContactTable() = default;
  ContactTable(const ContactTable &) = delete;
  ContactTable &operator=(const ContactTable &) = delete;

  static std::uint64_t MakeKey(std::uint32_t slotA, std::uint32_t slotB);

  void Clear();
  ContactRecord *Find(std::uint64_t key);
  // Renvoie l'enregistrement existant si la clé est déjà présente.
  ContactRecord &FindOrInsert(std::uint64_t key, bool &isNew);
  void Remove(std::uint64_t key);

  int GetCount() const { return m_count; }
  int GetSlotCount() const { return static_cast<int>(SlotCount); }
  bool IsUsed(int slot) const { return m_states[slot] == SlotState::Used; }
  ContactRecord &GetRecord(int slot) { return m_records[slot]; }
  const ContactRecord &GetRecord(int slot) const { return m_records[slot]; }

private:
  enum class SlotState : std::uint8_t { Empty, Used, Removed };

  static std::size_t HashKey(std::uint64_t key);

  ContactRecord m_records[SlotCount]{};
  SlotState m_states[SlotCount]{};
  int m_count = 0;
};
} // namespace zorynth::physics

#endif // __CONTACT_TABLE
