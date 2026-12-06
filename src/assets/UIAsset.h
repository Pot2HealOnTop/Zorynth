#ifndef __UI_ASSET
#define __UI_ASSET

#include "assets/Asset.h"
#include "assets/AssetHandle.h"
#include "assets/AssetKey.h"
#include "ui/UIElement.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
struct UIElementType;

class UIAsset : public Asset {
public:
  static constexpr int MaxElements = 256;
  static constexpr int MaxNestingDepth = 16;
  static constexpr std::string_view TypeKey = "type";
  static constexpr std::string_view ChildrenKey = "children";
  static constexpr std::string_view SourcesKey = "sources";
  static constexpr std::string_view SourceValueKey = "value";
  static constexpr std::string_view SourceFilterKey = "filter";
  static constexpr std::string_view SourceParamsKey = "params";

  explicit UIAsset(AssetKey<UIAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  void ApplyTo(UIElement &element, AssetManager &assets) const;
  Handle<UIElement> Instantiate(UIElement &parent, AssetManager &assets) const;
  bool HasRootType() const { return m_rootType != nullptr; }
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
    AssetHandle<UIAsset> Reference;
  };

  static void CheckElement(YamlNode description, ElementLayerKind kind);
  void ReadRootType(YamlNode root, int level);
  static void CheckReference(YamlNode description);
  static AssetHandle<UIAsset> FindReference(YamlNode type,
                                            AssetManager &assets);
  void CollectChildren(YamlNode children, int parentIndex, int level,
                       AssetManager &assets);
  int AddLayer(YamlNode id, YamlNode description, int parentIndex, int level,
               AssetManager &assets);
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
  const UIElementType *m_rootType = nullptr;
  YamlNode m_rootLayers[YamlHierarchy::MaxDepth]{};
  int m_rootLayerCount = 0;
  ElementLayers m_elements[MaxElements]{};
  int m_elementCount = 0;
};
} // namespace zorynth

#endif // __UI_ASSET
