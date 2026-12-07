#include "core/EntityDirectory.h"
#include "core/Entity.h"
#include "core/Fatal.h"

void zorynth::EntityDirectory::Add(std::string_view id, Handle<Entity> entity) {
  if (Find(id).IsValid()) {
    Fatal("EntityDirectory::Add: id already used");
  }
  if (m_count >= MaxEntries) {
    Fatal("EntityDirectory::Add: too many entries");
  }
  m_ids[m_count] = id;
  m_entities[m_count] = entity;
  m_count++;
}

zorynth::Handle<zorynth::Entity>
zorynth::EntityDirectory::Find(std::string_view id) const {
  for (int index = 0; index < m_count; index++) {
    if (m_ids[index] == id) {
      return m_entities[index];
    }
  }
  return {};
}

std::string_view zorynth::EntityDirectory::GetId(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("EntityDirectory::GetId: index out of range");
  }
  return m_ids[index];
}

zorynth::Handle<zorynth::Entity>
zorynth::EntityDirectory::GetEntity(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("EntityDirectory::GetEntity: index out of range");
  }
  return m_entities[index];
}
