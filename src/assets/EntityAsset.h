#ifndef __ENTITY_ASSET
#define __ENTITY_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;

class EntityAsset : public Asset {
public:
  static constexpr std::string_view ComponentsKey = "components";

  explicit EntityAsset(AssetKey<EntityAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  int GetLevelCount() const { return m_hierarchy.GetCount(); }
  YamlNode GetComponents(int level) const;

private:
  static void CheckLevel(YamlNode root);
  static void CheckComponents(YamlNode components);

  YamlHierarchy m_hierarchy;
};
} // namespace zorynth

#endif // __ENTITY_ASSET
