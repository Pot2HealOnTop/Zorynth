#ifndef __SCENE_ASSET
#define __SCENE_ASSET

#include "assets/Asset.h"
#include "assets/AssetHandle.h"
#include "assets/AssetKey.h"
#include "assets/EntityAsset.h"
#include "assets/MusicAsset.h"
#include "assets/UIAsset.h"
#include "core/EntityDirectory.h"
#include "core/Handle.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class ComponentLayers;
class Entity;
class World;

class SceneAsset : public Asset {
public:
  static constexpr int MaxEntities = 256;
  static constexpr std::string_view EntitiesKey = "entities";
  static constexpr std::string_view EntityKey = "entity";
  static constexpr std::string_view ComponentsKey = "components";
  static constexpr std::string_view ChildrenKey = "children";
  static constexpr std::string_view FolderKey = "folder";
  static constexpr std::string_view UIKey = "ui";
  static constexpr std::string_view MusicKey = "music";

  explicit SceneAsset(AssetKey<SceneAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);
  static bool IsFolder(YamlNode description);

  void Spawn(World &world, AssetManager &assets) const;
  void Spawn(World &world, AssetManager &assets,
             EntityDirectory &directory) const;
  const AssetHandle<UIAsset> &GetUI() const { return m_ui; }
  const AssetHandle<MusicAsset> &GetMusic() const { return m_music; }

private:
  struct Entry {
    YamlNode Id;
    YamlNode Description;
    int ParentIndex = -1;
    AssetHandle<EntityAsset> Reference;
  };

  static void BuildLayers(const Entry &entry, ComponentLayers &layers);
  static void CheckRoot(YamlNode root);
  static void CheckEntity(YamlNode entity);
  static void CheckFolder(YamlNode id, YamlNode folder);
  void ReadUI(YamlNode path, AssetManager &assets);
  void ReadMusic(YamlNode path, AssetManager &assets);
  void CollectEntities(YamlNode entities, int parentIndex,
                       AssetManager &assets);
  void AddEntry(YamlNode id, YamlNode description, int parentIndex,
                AssetManager &assets);
  int FindEntry(std::string_view id) const;
  static void AttachToParent(Handle<Entity> child, Handle<Entity> parent,
                             YamlNode childDescription);

  static_assert(MaxEntities <= EntityDirectory::MaxEntries,
                "every scene entity must fit in the entity directory");

  YamlDocument m_document;
  Entry m_entries[MaxEntities]{};
  int m_entryCount = 0;
  AssetHandle<UIAsset> m_ui;
  AssetHandle<MusicAsset> m_music;
};
} // namespace zorynth

#endif // __SCENE_ASSET
