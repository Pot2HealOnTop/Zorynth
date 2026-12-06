#include "assets/ComponentLayers.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/World.h"
#include "yaml/YamlFieldReader.h"
#include <string>

void zorynth::ComponentLayers::Check(YamlNode components) {
  if (!components.IsMapping()) {
    components.Fail("expected a mapping of component types");
  }
  const int count = components.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = components.GetKey(index);
    if (ComponentRegistry::Find(key.GetScalar()) == nullptr) {
      key.Fail("unknown component type '" + std::string(key.GetScalar()) + "'");
    }
    if (!components.GetValue(index).IsMapping()) {
      components.GetValue(index).Fail(
          "expected a mapping of fields, write {} for none");
    }
  }
}

void zorynth::ComponentLayers::CheckDebug(
    [[maybe_unused]] YamlNode debugComponents) {
#ifdef ZORYNTH_DEBUG
  Check(debugComponents);
#endif
}

void zorynth::ComponentLayers::AddDebug(
    [[maybe_unused]] YamlNode debugComponents) {
#ifdef ZORYNTH_DEBUG
  Add(debugComponents);
#endif
}

void zorynth::ComponentLayers::Add(YamlNode components) {
  if (!components.IsValid()) {
    return;
  }
  if (m_count >= MaxLayers) {
    Fatal("ComponentLayers::Add: too many layers");
  }
  m_layers[m_count] = components;
  m_count++;
}

zorynth::Handle<zorynth::Entity>
zorynth::ComponentLayers::Spawn(World &world, AssetManager &assets) const {
  const Handle<Entity> entity = Create(world);
  Apply(entity, assets, nullptr);
  return entity;
}

zorynth::Handle<zorynth::Entity>
zorynth::ComponentLayers::Create(World &world) const {
  const Handle<Entity> entity = world.Spawn();
  for (int layer = 0; layer < m_count; layer++) {
    AddComponents(entity.Get(), m_layers[layer]);
  }
  return entity;
}

void zorynth::ComponentLayers::Apply(Handle<Entity> entity,
                                     AssetManager &assets,
                                     const EntityDirectory *directory) const {
  for (int layer = 0; layer < m_count; layer++) {
    ApplyComponents(entity, m_layers[layer], assets, directory);
  }
}

void zorynth::ComponentLayers::AddComponents(Entity &entity,
                                             YamlNode components) {
  const int count = components.GetCount();
  for (int index = 0; index < count; index++) {
    const ComponentType &type =
        *ComponentRegistry::Find(components.GetKey(index).GetScalar());
    if (!type.Find(entity).IsValid()) {
      type.Add(entity);
    }
  }
}

void zorynth::ComponentLayers::ApplyComponents(
    Handle<Entity> entity, YamlNode components, AssetManager &assets,
    const EntityDirectory *directory) {
  const int count = components.GetCount();
  for (int index = 0; index < count; index++) {
    const ComponentType &type =
        *ComponentRegistry::Find(components.GetKey(index).GetScalar());
    YamlFieldReader reader(components.GetValue(index), assets, entity,
                           directory);
    type.Find(entity.Get()).Get().Describe(reader);
    reader.CheckAllFieldsRead();
  }
}
