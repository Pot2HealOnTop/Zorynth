#ifndef __SCENE_ASSET
#define __SCENE_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class World;

class SceneAsset : public Asset {
public:
  static constexpr std::string_view EntitiesKey = "entities";
  static constexpr std::string_view ComponentsKey = "components";

  explicit SceneAsset(AssetKey<SceneAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  YamlNode GetEntities() const;

  void Spawn(World &world, AssetManager &assets) const;

private:
  static void CheckRoot(YamlNode root);
  static void CheckEntities(YamlNode entities);
  static void CheckEntity(YamlNode entity);

  YamlDocument m_document;
};
} // namespace zorynth

#endif // __SCENE_ASSET
