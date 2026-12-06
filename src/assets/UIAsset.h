#ifndef __UI_ASSET
#define __UI_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "ui/UIElement.h"
#include "yaml/YamlHierarchy.h"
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
  bool HasId(std::string_view id) const;

private:
  static constexpr int RootIndex = -1;
  static constexpr int NotFound = -1;

  enum class ElementLayerKind { Root, Declaration, Override };

  struct ElementLayers {
    YamlNode Id;
    int ParentIndex = RootIndex;
    int LastLevel = -1;
    YamlNode Layers[YamlHierarchy::MaxDepth]{};
    int LayerCount = 0;
  };

  static void CheckElement(YamlNode description, ElementLayerKind kind);
  void CollectChildren(YamlNode children, int parentIndex, int level);
  int AddLayer(YamlNode id, YamlNode description, int parentIndex, int level);
  int FindElement(std::string_view id) const;
  static void AddSources(UIElement &element, const YamlNode *layers,
                         int layerCount, AssetManager &assets);
  static void AddSource(UIElement &element, YamlNode name, YamlNode description,
                        AssetManager &assets);
  static void AddValueSource(UIElement &element, YamlNode name,
                             YamlNode description, AssetManager &assets);
  static void AddFilteredSource(UIElement &element, YamlNode name,
                                YamlNode description);
  void ApplyLayers(UIElement &element, const YamlNode *layers, int layerCount,
                   AssetManager &assets) const;
  void ApplyFields(UIElement &element, YamlNode description,
                   AssetManager &assets) const;
  void AddChildren(UIElement &parent, int parentIndex,
                   AssetManager &assets) const;

  YamlHierarchy m_hierarchy;
  YamlNode m_rootLayers[YamlHierarchy::MaxDepth]{};
  int m_rootLayerCount = 0;
  ElementLayers m_elements[MaxElements]{};
  int m_elementCount = 0;
};
} // namespace zorynth

#endif // __UI_ASSET
