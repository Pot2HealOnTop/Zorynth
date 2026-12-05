#include "assets/SceneAsset.h"
#include "assets/AssetDeclaration.h"
#include "assets/ComponentLayers.h"
#include <filesystem>
#include <string>
#include <system_error>

bool zorynth::SceneAsset::Load(std::string_view path, AssetManager &) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_document.Load(path);
  CheckRoot(m_document.GetRoot());
  return true;
}

zorynth::YamlNode zorynth::SceneAsset::GetEntities() const {
  const YamlNode root = m_document.GetRoot();
  return root.IsValid() ? root.Find(EntitiesKey) : YamlNode{};
}

void zorynth::SceneAsset::Spawn(World &world, AssetManager &assets) const {
  const YamlNode entities = GetEntities();
  if (!entities.IsValid()) {
    return;
  }
  const int count = entities.GetCount();
  for (int index = 0; index < count; index++) {
    ComponentLayers layers;
    layers.Add(entities.GetValue(index).Find(ComponentsKey));
    layers.Spawn(world, assets);
  }
}

void zorynth::SceneAsset::CheckRoot(YamlNode root) {
  if (!root.IsValid()) {
    return;
  }
  if (!root.IsMapping()) {
    root.Fail("expected a mapping at the root of the file");
  }
  const int count = root.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = root.GetKey(index);
    if (key.GetScalar() != EntitiesKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "', expected '" + std::string(EntitiesKey) + "'");
    }
    CheckEntities(root.GetValue(index));
  }
}

void zorynth::SceneAsset::CheckEntities(YamlNode entities) {
  if (!entities.IsMapping()) {
    entities.Fail("expected a mapping of entity ids");
  }
  const int count = entities.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode id = entities.GetKey(index);
    if (!IsValidAssetName(id.GetScalar())) {
      id.Fail("entity id must be lowercase letters, digits or '_'");
    }
    CheckEntity(entities.GetValue(index));
  }
}

void zorynth::SceneAsset::CheckEntity(YamlNode entity) {
  if (!entity.IsMapping()) {
    entity.Fail("expected a mapping describing the entity");
  }
  const int count = entity.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = entity.GetKey(index);
    if (key.GetScalar() != ComponentsKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "', expected '" + std::string(ComponentsKey) + "'");
    }
    ComponentLayers::Check(entity.GetValue(index));
  }
}
