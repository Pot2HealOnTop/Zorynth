#ifndef __UI_ASSET_EDITOR
#define __UI_ASSET_EDITOR

#include "assets/AssetHandle.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "editor/EditorHistory.h"
#include "editor/EditorSplitLayout.h"
#include "ui/IUIButtonListener.h"
#include "ui/IUIContextMenuListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include <SFML/Graphics/Color.hpp>
#include <string>
#include <string_view>

namespace zorynth {
namespace action {
class UI;
}
class AssetManager;
class EditorAssetList;
class UIButton;
class UIAsset;
class UIInspector;
class UIContextMenu;
class UITextField;
class UIText;
class UITreeNode;
class UITreeView;

class UIAssetEditor : public UIElement,
                      public IUIButtonListener,
                      public IUIContextMenuListener,
                      public FatalListener {
public:
  static constexpr std::string_view EditorAssetFolder = "assets/editor/";
  static constexpr int MaxTreeNodes = 256;
  static constexpr float MinPreviewWidth = 160.f;
  static constexpr sf::Color SelectionOutlineColor{255, 200, 40};
  static constexpr float SelectionOutlineThickness = 2.f;

  bool Open(std::string_view path);
  bool Save();
  bool CreateScreen(std::string_view name);
  bool CreateElement(std::string_view name);
  bool AddChildElement(std::string_view id, std::string_view type);
  bool RemoveSelectedElement();
  bool CopySelectedElement();
  bool PasteAsChild();
  bool DuplicateSelectedElement();
  bool RenameSelectedElement(std::string_view id);
  bool ConvertSelectedToAsset(std::string_view name);
  bool AddSource(std::string_view name, std::string_view type);
  bool IsModified() const { return m_isModified; }
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }
  YamlDocument &GetDocument() { return m_document; }
  YamlNode GetSelectedMapping() const;

  void OnButtonPressed(UIButton &button) override;
  void OnFatal() override;
  void OnContextAction(int action) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  bool OnContextClick(UIElement &target, sf::Vector2f point) override;
  void DrawOverlay(sf::RenderTarget &target,
                   sf::RenderStates states) const override;

private:
  void HandleShortcuts(const action::UI &actions);
  void RecordHistory(const action::UI &actions);
  bool UndoChange();
  bool RedoChange();
  bool RestoreText(const std::string &text, std::string_view message);
  enum class TreeNodeKind { Element, Sources, Pass };
  enum class ContextAction {
    Copy,
    PasteAsChild,
    Duplicate,
    Rename,
    Remove,
    AddSource,
    ConvertToAsset
  };
  static constexpr int MaxContextActions = 7;

  void AddContextAction(UIContextMenu &menu, std::string_view label,
                        ContextAction action);
  bool InsertElement(int parentIndex, std::string_view baseId,
                     const std::string &text);

  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListAssets(AssetManager &assets);
  std::string WriteNewAsset(std::string_view folder, std::string_view name,
                            std::string_view content);
  void SuggestChildTypes();
  void ShowStatus(std::string_view message);
  void ClearPreview();
  Handle<UIElement> ShowPreview();
  void RequestOpen(std::string_view path);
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

  Handle<EditorAssetList> m_assetList;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  Handle<UIElement> m_preview;
  EditorSplitLayout m_splitLayout;
  AssetManager *m_assets = nullptr;
  AssetHandle<UIAsset> m_previewAsset;
  Handle<UITreeNode> m_treeNodes[MaxTreeNodes]{};
  YamlNode m_treeMappings[MaxTreeNodes]{};
  Handle<UIElement> m_treeElements[MaxTreeNodes]{};
  int m_treeParentIndices[MaxTreeNodes]{};
  std::string m_treeIds[MaxTreeNodes];
  TreeNodeKind m_treeNodeKinds[MaxTreeNodes]{};
  Handle<UITextField> m_childId;
  ContextAction m_contextActions[MaxContextActions]{};
  int m_contextActionCount = 0;
  std::string m_copiedId;
  std::string m_copiedText;
  Handle<UITextField> m_childType;
  Handle<UIButton> m_addChildButton;
  Handle<UIButton> m_removeElementButton;
  Handle<UIButton> m_addSourceButton;
  Handle<UIInspector> m_inspector;
  Handle<UITreeNode> m_inspectedNode;
  Handle<UIButton> m_saveButton;
  Handle<UITextField> m_search;
  Handle<UITextField> m_newAssetName;
  Handle<UIButton> m_newScreenButton;
  Handle<UIButton> m_newElementButton;
  bool m_isModified = false;
  std::string m_discardConfirmationPath;
  int m_treeNodeCount = 0;
  YamlDocument m_document;
  EditorHistory m_history;
  std::string m_openedPath;
};
} // namespace zorynth

#endif // __UI_ASSET_EDITOR
