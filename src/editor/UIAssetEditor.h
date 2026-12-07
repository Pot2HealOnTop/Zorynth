#ifndef __UI_ASSET_EDITOR
#define __UI_ASSET_EDITOR

#include "assets/AssetHandle.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class UIButton;
class UIScrollView;
class UIAsset;
class UIInspector;
class UITextField;
class UISplitter;
class UIText;
class UITreeNode;
class UITreeView;

class UIAssetEditor : public UIElement,
                      public IUIButtonListener,
                      public FatalListener {
public:
  static constexpr int MaxListedAssets = static_cast<int>(MaxChildren);
  static constexpr std::string_view EditorAssetFolder = "assets/editor/";
  static constexpr int MaxTreeNodes = 256;
  static constexpr int MaxResizedParts = 16;
  static constexpr float MinPreviewWidth = 160.f;

  bool Open(std::string_view path);
  bool Save();
  bool CreateScreen(std::string_view name);
  bool CreateElement(std::string_view name);
  bool AddChildElement(std::string_view id, std::string_view type);
  bool RemoveSelectedElement();
  bool AddSource(std::string_view name, std::string_view type);
  bool IsModified() const { return m_isModified; }
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }
  YamlDocument &GetDocument() { return m_document; }
  YamlNode GetSelectedMapping() const;

  void OnButtonPressed(UIButton &button) override;
  void OnFatal() override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  enum class TreeNodeKind { Element, Sources, Pass };

  struct ResizedPart {
    Handle<UIElement> Element;
    sf::Vector2f BasePosition;
    sf::Vector2f BaseSize;
  };

  template <typename T> Handle<T> FindPart(std::string_view name);
  int AddResizedPart(Handle<UIElement> element);
  void ResizePart(int index, sf::Vector2f positionDelta,
                  sf::Vector2f sizeDelta);
  void ApplySplitters();
  void KeepPreviewWidth();
  void ListAssets(AssetManager &assets);
  void AddAssetButton(std::string_view path, AssetManager &assets);
  void ShowStatus(std::string_view message);
  void ClearPreview();
  Handle<UIElement> ShowPreview();
  void RequestOpen(std::string_view path);
  void FilterAssets();
  bool ListAsset(std::string_view path, AssetManager &assets);
  bool CreateAsset(std::string_view folder, std::string_view name,
                   std::string_view content);
  void RefreshModified();
  void Reopen();
  int FindSelectedNodeIndex() const;
  void InspectSelection();
  void ClearTree();
  void BuildTree(Handle<UIElement> previewRoot);
  void AddChildNodes(Handle<UITreeNode> parent, int parentIndex,
                     YamlNode element, Handle<UIElement> previewElement);
  int RegisterTreeNode(Handle<UITreeNode> node, YamlNode mapping,
                       Handle<UIElement> previewElement, int parentIndex,
                       std::string_view id);
  void AddSourcesNode(Handle<UITreeNode> elementNode, int elementIndex);
  void AddPassNode(Handle<UITreeNode> elementNode, int elementIndex);
  void InspectPass(int index);
  bool IsInstance(YamlNode element) const;
  bool IsElementNode(int index) const {
    return m_treeNodeKinds[index] == TreeNodeKind::Element;
  }
  bool IsSourcesNode(int index) const {
    return m_treeNodeKinds[index] == TreeNodeKind::Sources;
  }
  bool IsPassNode(int index) const {
    return m_treeNodeKinds[index] == TreeNodeKind::Pass;
  }
  int FindSourcesNodeIndex(int elementIndex) const;
  bool IsKnownElementType(std::string_view type) const;
  int FindChildNodeIndex(int parentIndex, std::string_view id) const;

  Handle<UIScrollView> m_assetList;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  Handle<UIElement> m_preview;
  Handle<UISplitter> m_sidebarSplitter;
  Handle<UISplitter> m_inspectorSplitter;
  Handle<UISplitter> m_listSplitter;
  ResizedPart m_resizedParts[MaxResizedParts]{};
  int m_resizedPartCount = 0;
  int m_sidebarPart = 0;
  int m_titlePart = 0;
  int m_statusPart = 0;
  int m_previewPart = 0;
  int m_inspectorPart = 0;
  int m_assetListPart = 0;
  int m_treePart = 0;
  AssetManager *m_assets = nullptr;
  AssetHandle<UIAsset> m_previewAsset;
  Handle<UITreeNode> m_treeNodes[MaxTreeNodes]{};
  YamlNode m_treeMappings[MaxTreeNodes]{};
  Handle<UIElement> m_treeElements[MaxTreeNodes]{};
  int m_treeParentIndices[MaxTreeNodes]{};
  std::string m_treeIds[MaxTreeNodes];
  TreeNodeKind m_treeNodeKinds[MaxTreeNodes]{};
  Handle<UITextField> m_childId;
  Handle<UITextField> m_childType;
  Handle<UIButton> m_addChildButton;
  Handle<UIButton> m_removeElementButton;
  Handle<UIButton> m_addSourceButton;
  int m_elementToolsPart = 0;
  Handle<UIInspector> m_inspector;
  Handle<UITreeNode> m_inspectedNode;
  Handle<UIButton> m_saveButton;
  Handle<UITextField> m_search;
  Handle<UITextField> m_newAssetName;
  Handle<UIButton> m_newScreenButton;
  Handle<UIButton> m_newElementButton;
  std::string m_appliedFilter;
  bool m_isModified = false;
  std::string m_discardConfirmationPath;
  int m_treeNodeCount = 0;
  Handle<UIButton> m_assetButtons[MaxListedAssets]{};
  std::string_view m_assetPaths[MaxListedAssets]{};
  int m_assetCount = 0;
  YamlDocument m_document;
  std::string m_openedPath;
};
} // namespace zorynth

#endif // __UI_ASSET_EDITOR
