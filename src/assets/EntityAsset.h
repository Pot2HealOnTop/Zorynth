#ifndef __ENTITY_ASSET
#define __ENTITY_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "assets/ComponentLayers.h"
#include "core/Handle.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class Entity;
class World;

class EntityAsset : public Asset {
public:
  static constexpr std::string_view ComponentsKey = "components";

  explicit EntityAsset(AssetKey<EntityAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  int GetLevelCount() const { return m_hierarchy.GetCount(); }
  YamlNode GetComponents(int level) const;
  YamlNode GetDebugComponents(int level) const;

  void AddLayersTo(ComponentLayers &layers) const;
  Handle<Entity> Spawn(World &world, AssetManager &assets) const;
  void ApplyTo(Handle<Entity> entity, AssetManager &assets) const;

private:
  static void CheckLevel(YamlNode root);
  YamlNode FindInLevel(int level, std::string_view key) const;

  YamlHierarchy m_hierarchy;
};
} // namespace zorynth

#endif // __ENTITY_ASSET
