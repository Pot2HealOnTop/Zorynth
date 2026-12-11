#include "assets/SceneAsset.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/ComponentLayers.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/EntityDirectory.h"
#include <filesystem>
#include <string>
#include <system_error>

bool zorynth::SceneAsset::Load(std::string_view path, AssetManager &assets) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_document.Load(path);
  const YamlNode root = m_document.GetRoot();
  CheckRoot(root);
  if (root.IsValid() && root.Find(EntitiesKey).IsValid()) {
    CollectEntities(root.Find(EntitiesKey), -1, assets);
  }
  if (root.IsValid() && root.Find(UIKey).IsValid()) {
    ReadUI(root.Find(UIKey), assets);
  }
  if (root.IsValid() && root.Find(MusicKey).IsValid()) {
    ReadMusic(root.Find(MusicKey), assets);
  }
  return true;
}

bool zorynth::SceneAsset::IsFolder(YamlNode description) {
  return description.IsMapping() && description.Find(FolderKey).IsValid();
}

void zorynth::SceneAsset::Spawn(World &world, AssetManager &assets) const {
  EntityDirectory directory;
  Spawn(world, assets, directory);
}

void zorynth::SceneAsset::Spawn(World &world, AssetManager &assets,
                                EntityDirectory &directory) const {
  Handle<Entity> spawned[MaxEntities];
  for (int index = 0; index < m_entryCount; index++) {
    const Entry &entry = m_entries[index];
    ComponentLayers layers;
    BuildLayers(entry, layers);
    spawned[index] = layers.Create(world);
    directory.Add(entry.Id.GetScalar(), spawned[index]);
    if (entry.ParentIndex >= 0) {
      AttachToParent(spawned[index], spawned[entry.ParentIndex],
                     entry.Description);
    }
  }
  for (int index = 0; index < m_entryCount; index++) {
    ComponentLayers layers;
    BuildLayers(m_entries[index], layers);
    layers.Apply(spawned[index], assets, &directory);
  }
}

void zorynth::SceneAsset::BuildLayers(const Entry &entry,
                                      ComponentLayers &layers) {
  if (entry.Reference.IsValid()) {
    entry.Reference->AddLayersTo(layers);
  }
  layers.Add(entry.Description.Find(ComponentsKey));
  layers.AddDebug(entry.Description.Find(ComponentLayers::DebugComponentsKey));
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
    if (key.GetScalar() != EntitiesKey && key.GetScalar() != UIKey &&
        key.GetScalar() != MusicKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "', expected '" + std::string(EntitiesKey) + "', '" +
               std::string(UIKey) + "' or '" + std::string(MusicKey) + "'");
    }
  }
}

void zorynth::SceneAsset::CheckEntity(YamlNode entity) {
  if (!entity.IsMapping()) {
    entity.Fail("expected a mapping describing the entity");
  }
  const int count = entity.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = entity.GetKey(index);
    if (key.GetScalar() == ComponentsKey) {
      ComponentLayers::Check(entity.GetValue(index));
    } else if (key.GetScalar() == ComponentLayers::DebugComponentsKey) {
      ComponentLayers::CheckDebug(entity.GetValue(index));
    } else if (key.GetScalar() != EntityKey && key.GetScalar() != ChildrenKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "', expected '" + std::string(EntityKey) + "', '" +
               std::string(ComponentsKey) + "', '" +
               std::string(ComponentLayers::DebugComponentsKey) + "' or '" +
               std::string(ChildrenKey) + "'");
    }
  }
}

void zorynth::SceneAsset::CheckFolder(YamlNode id, YamlNode folder) {
  if (!IsValidAssetName(id.GetScalar())) {
    id.Fail("folder name must be lowercase letters, digits or '_'");
  }
  const int count = folder.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = folder.GetKey(index);
    const YamlNode value = folder.GetValue(index);
    if (key.GetScalar() == FolderKey) {
      if (!value.IsScalar() || value.GetScalar() != "true") {
        value.Fail("expected 'true' to mark a folder");
      }
    } else if (key.GetScalar() != ChildrenKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "' in a folder, expected '" + std::string(FolderKey) + "' or '" +
               std::string(ChildrenKey) + "'");
    }
  }
}

void zorynth::SceneAsset::CollectEntities(YamlNode entities, int parentIndex,
                                          AssetManager &assets) {
  if (!entities.IsMapping()) {
    entities.Fail("expected a mapping of entity ids");
  }
  const int count = entities.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode description = entities.GetValue(index);
    if (IsFolder(description)) {
      CheckFolder(entities.GetKey(index), description);
      const YamlNode children = description.Find(ChildrenKey);
      if (children.IsValid()) {
        CollectEntities(children, parentIndex, assets);
      }
      continue;
    }
    AddEntry(entities.GetKey(index), description, parentIndex, assets);
    const YamlNode children = description.Find(ChildrenKey);
    if (children.IsValid()) {
      CollectEntities(children, m_entryCount - 1, assets);
    }
  }
}

void zorynth::SceneAsset::AddEntry(YamlNode id, YamlNode description,
                                   int parentIndex, AssetManager &assets) {
  if (!IsValidAssetName(id.GetScalar())) {
    id.Fail("entity id must be lowercase letters, digits or '_'");
  }
  if (FindEntry(id.GetScalar()) >= 0) {
    id.Fail("entity id '" + std::string(id.GetScalar()) +
            "' is already used in this scene");
  }
  if (m_entryCount >= MaxEntities) {
    id.Fail("too many entities (max " + std::to_string(MaxEntities) + ")");
  }
  CheckEntity(description);
  Entry &entry = m_entries[m_entryCount];
  entry.Id = id;
  entry.Description = description;
  entry.ParentIndex = parentIndex;
  const YamlNode path = description.Find(EntityKey);
  if (path.IsValid()) {
    const SoftAsset<EntityAsset> entityAsset =
        assets.FindByPath<EntityAsset>(path.GetScalar());
    if (entityAsset.IsNull()) {
      path.Fail("unknown entity asset '" + std::string(path.GetScalar()) + "'");
    }
    entry.Reference = assets.Load(entityAsset.GetKey());
  }
  m_entryCount++;
}

void zorynth::SceneAsset::ReadUI(YamlNode path, AssetManager &assets) {
  if (!path.IsScalar()) {
    path.Fail("expected the path of a UI asset");
  }
  const SoftAsset<UIAsset> uiAsset =
      assets.FindByPath<UIAsset>(path.GetScalar());
  if (uiAsset.IsNull()) {
    path.Fail("unknown UI asset '" + std::string(path.GetScalar()) + "'");
  }
  m_ui = assets.Load(uiAsset.GetKey());
}

int zorynth::SceneAsset::FindEntry(std::string_view id) const {
  for (int index = 0; index < m_entryCount; index++) {
    if (m_entries[index].Id.GetScalar() == id) {
      return index;
    }
  }
  return -1;
}

void zorynth::SceneAsset::AttachToParent(Handle<Entity> child,
                                         Handle<Entity> parent,
                                         YamlNode childDescription) {
  const Handle<Transform> childTransform =
      child.Get().GetComponent<Transform>();
  const Handle<Transform> parentTransform =
      parent.Get().GetComponent<Transform>();
  if (!childTransform.IsValid() || !parentTransform.IsValid()) {
    childDescription.Fail(
        "a child entity and its parent both need a Transform");
  }
  childTransform.Get().SetParent(parentTransform, false);
}

void zorynth::SceneAsset::ReadMusic(YamlNode path, AssetManager &assets) {
  if (!path.IsScalar()) {
    path.Fail("expected the path of a music asset");
  }
  const SoftAsset<MusicAsset> musicAsset =
      assets.FindByPath<MusicAsset>(path.GetScalar());
  if (musicAsset.IsNull()) {
    path.Fail("unknown music asset '" + std::string(path.GetScalar()) + "'");
  }
  m_music = assets.Load(musicAsset.GetKey());
}
