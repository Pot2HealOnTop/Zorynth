#ifndef __UI_LAYOUT
#define __UI_LAYOUT

#include "assets/AssetHandle.h"
#include "core/Handle.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <memory>
#include <string_view>

namespace zorynth {
class AssetManager;
class UIAsset;
class UIElement;
struct UIElementType;

class UILayout {
public:
  static constexpr int MaxElements = 256;
  static constexpr int MaxLayers = 16;
  static constexpr std::string_view TypeKey = "type";
  static constexpr std::string_view ChildrenKey = "children";
  static constexpr std::string_view SourcesKey = "sources";
  static constexpr std::string_view SourceValueKey = "value";
  static constexpr std::string_view EditorValueKey = "editor";
  static constexpr std::string_view SourceFilterKey = "filter";
  static constexpr std::string_view SourceParamsKey = "params";
  static constexpr std::string_view PassKey = "pass";

  UILayout() = default;
  UILayout(const UILayout &) = delete;
  UILayout(UILayout &&) = delete;
  UILayout &operator=(const UILayout &) = delete;
  UILayout &operator=(UILayout &&) = delete;
  ~UILayout();

  void AddRoot(YamlNode root, int level, AssetManager &assets);
  void AddInstanceRoot(YamlNode description, int level, AssetManager &assets);
  void BuildInstances(AssetManager &assets);
  void ApplyTo(UIElement &element, AssetManager &assets) const;
  Handle<UIElement> Instantiate(UIElement &parent, AssetManager &assets) const;
  bool HasRootType() const { return m_rootType != nullptr; }
  bool HasId(std::string_view id) const;

private:
  static constexpr int RootIndex = -1;
  static constexpr int NotFound = -1;

  enum class ElementLayerKind { Root, Instance, Declaration, Override };

  struct ElementLayers {
    YamlNode Id;
    int ParentIndex = RootIndex;
    int LastLevel = -1;
    YamlNode Layers[MaxLayers]{};
    int LayerCount = 0;
    AssetHandle<UIAsset> Reference;
    std::unique_ptr<UILayout> Instance;
  };

  static void CheckElement(YamlNode description, ElementLayerKind kind);
  void ReadRootType(YamlNode root, int level);
  void AddRootLayer(YamlNode root, int level, AssetManager &assets);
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
  static void AddDefaultValueSource(UIElement &element, YamlNode name,
                                    YamlNode typeName, AssetManager &assets);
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
  static void CheckPassAllowed(YamlNode description,
                               const ElementLayers &element);
  static void PassSources(UIElement &instance, const UIElement &parent,
                          const ElementLayers &element);
  static void PassSource(UIElement &instance, const UIElement &parent,
                         YamlNode name, YamlNode sourceName);

  const UIElementType *m_rootType = nullptr;
  YamlNode m_rootLayers[MaxLayers]{};
  int m_rootLayerCount = 0;
  ElementLayers m_elements[MaxElements]{};
  int m_elementCount = 0;
};
} // namespace zorynth

#endif // __UI_LAYOUT
