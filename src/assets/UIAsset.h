#ifndef __UI_ASSET
#define __UI_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;

class UIAsset : public Asset {
public:
  static constexpr int MaxElements = 256;
  static constexpr std::string_view TypeKey = "type";
  static constexpr std::string_view ChildrenKey = "children";
  static constexpr std::string_view SourcesKey = "sources";
  static constexpr std::string_view SourceValueKey = "value";
  static constexpr std::string_view SourceFilterKey = "filter";
  static constexpr std::string_view SourceParamsKey = "params";

  explicit UIAsset(AssetKey<UIAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  void ApplyTo(UIElement &element, AssetManager &assets) const;

private:
  static void CheckElement(YamlNode description, bool isRoot);
  void CollectChildren(YamlNode children);
  void AddId(YamlNode id);
  bool HasId(std::string_view id) const;
  static void AddSources(UIElement &element, YamlNode sources,
                         AssetManager &assets);
  static void AddValueSource(UIElement &element, YamlNode name,
                             YamlNode description, AssetManager &assets);
  static void AddFilteredSource(UIElement &element, YamlNode name,
                                YamlNode description);
  static void ApplyFields(UIElement &element, YamlNode description,
                          AssetManager &assets);
  static void AddChildren(UIElement &parent, YamlNode children,
                          AssetManager &assets);

  YamlDocument m_document;
  YamlNode m_ids[MaxElements]{};
  int m_idCount = 0;
};
} // namespace zorynth

#endif // __UI_ASSET
