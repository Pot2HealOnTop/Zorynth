#ifndef __SCENE_ASSET
#define __SCENE_ASSET

#include "assets/Asset.h"
#include "assets/AssetHandle.h"
#include "assets/AssetKey.h"
#include "assets/EntityAsset.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class World;

class SceneAsset : public Asset {
public:
  static constexpr int MaxEntities = 256;
  static constexpr std::string_view EntitiesKey = "entities";
  static constexpr std::string_view EntityKey = "entity";
  static constexpr std::string_view ComponentsKey = "components";

  explicit SceneAsset(AssetKey<SceneAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  YamlNode GetEntities() const;

  void Spawn(World &world, AssetManager &assets) const;

private:
  static void CheckRoot(YamlNode root);
  static void CheckEntities(YamlNode entities);
  static void CheckEntity(YamlNode entity);
  void LoadEntityAssets(AssetManager &assets);

  YamlDocument m_document;
  AssetHandle<EntityAsset> m_entityAssets[MaxEntities]{};
};
} // namespace zorynth

#endif // __SCENE_ASSET
