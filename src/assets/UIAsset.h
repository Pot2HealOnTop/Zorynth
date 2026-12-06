#ifndef __UI_ASSET
#define __UI_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "assets/UILayout.h"
#include "ui/UIElement.h"
#include "yaml/YamlHierarchy.h"
#include <string_view>

namespace zorynth {
class AssetManager;

class UIAsset : public Asset {
public:
  static constexpr int MaxNestingDepth = 16;

  explicit UIAsset(AssetKey<UIAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  void ApplyTo(UIElement &element, AssetManager &assets) const {
    m_layout.ApplyTo(element, assets);
  }
  Handle<UIElement> Instantiate(UIElement &parent, AssetManager &assets) const {
    return m_layout.Instantiate(parent, assets);
  }
  bool HasRootType() const { return m_layout.HasRootType(); }
  int GetLevelCount() const { return m_hierarchy.GetCount(); }
  void AddLevelsTo(UILayout &layout, AssetManager &assets) const;
  static bool IsLoading(std::string_view path);

private:
  YamlHierarchy m_hierarchy;
  UILayout m_layout;
};
} // namespace zorynth

#endif // __UI_ASSET
