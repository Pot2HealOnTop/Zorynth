#include "editor/EditorComponentDescriber.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/World.h"

zorynth::EditorComponentDescriber::EditorComponentDescriber(
    AssetManager &assets)
    : m_world(std::make_unique<World>(assets)), m_entity(m_world->Spawn()) {}

zorynth::EditorComponentDescriber::~EditorComponentDescriber() = default;

void zorynth::EditorComponentDescriber::Describe(const ComponentType &type,
                                                 FieldVisitor &visitor) {
  Entity &entity = m_entity.Get();
  Handle<Component> component = type.Find(entity);
  if (!component.IsValid()) {
    component = type.Add(entity);
  }
  component.Get().Describe(visitor);
}
