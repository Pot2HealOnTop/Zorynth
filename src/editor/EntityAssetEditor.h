#ifndef __ENTITY_ASSET_EDITOR
#define __ENTITY_ASSET_EDITOR

#include "core/Fatal.h"
#include "core/Handle.h"
#include "editor/EditorHistory.h"
#include "editor/EditorSplitLayout.h"
#include "ui/IUIButtonListener.h"
#include "ui/IUIContextMenuListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
namespace action {
class UI;
}
class AssetManager;
class EditorAssetList;
class EditorComponentDescriber;
class FieldNameCollector;
class UIContextMenu;
class UIInspector;
class UIText;
class UITextField;
class UITreeNode;
class UITreeView;
class UIWorldView;
struct ComponentType;

class EntityAssetEditor : public UIElement,
                          public IUIButtonListener,
                          public IUIContextMenuListener,
                          public FatalListener {
public:
  static constexpr int MaxTreeNodes = static_cast<int>(MaxChildren);
  static constexpr int OwnDocument = -1;

  EntityAssetEditor();
  ~EntityAssetEditor() override;

  bool Open(std::string_view path);
  bool Save();
  bool CreateEntity(std::string_view name);
  bool AddComponent(std::string_view type);
  bool RemoveSelectedComponent();
  bool CopySelectedComponent();
  bool PasteComponentValues();
  bool IsModified() const { return m_isModified; }
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }
  YamlDocument &GetDocument() { return m_document; }

  void OnButtonPressed(UIButton &button) override;
  void OnFatal() override;
  void OnContextAction(int action) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  bool OnContextClick(UIElement &target, sf::Vector2f point) override;

private:
  void HandleShortcuts(const action::UI &actions);
  void RecordHistory(const action::UI &actions);
  bool UndoChange();
  bool RedoChange();
  void RestoreText(const std::string &text);
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListAssets(AssetManager &assets);
  bool ListAsset(std::string_view path, AssetManager &assets);
  void ShowStatus(std::string_view message);
  void SetupSplitLayout();
  void SuggestComponentTypes();
  void BuildTree();
  void LoadParents();
  bool IsInParents(std::string_view key, std::string_view type) const;
  void AddComponentNodes(Handle<UITreeNode> rootNode, YamlNode root,
                         std::string_view key, std::string_view labelSuffix);
  void AddInheritedComponentNodes(Handle<UITreeNode> rootNode,
                                  std::string_view key,
                                  std::string_view labelSuffix);
  bool AddComponentNode(Handle<UITreeNode> rootNode, YamlNode components,
                        int index, std::string_view label, int source,
                        std::string_view key);
  int CollectInheritedFields(std::string_view key, std::string_view type,
                             YamlNode (&fields)[YamlHierarchy::MaxDepth]) const;
  void InspectOverride(int index, const FieldNameCollector &fields);
  void RebuildTreeSelecting(const std::string &type);
  bool IsInherited(int index) const;
  const YamlDocument &GetSourceDocument(int index) const;
  void ClearTree();
  void RebuildTree();
  void ShowPreview();
  int FindComponentNodeIndex(std::string_view type) const;
  void InspectSelection();
  void InspectComponent(int index);
  void InspectRoot();
  void RebuildTreeSelectingRoot();
  void RefreshModified();
  void Reopen();
  void RequestOpen(std::string_view path);
  int FindSelectedNodeIndex() const;

  Handle<EditorAssetList> m_assetList;
  Handle<UITextField> m_search;
  Handle<UITextField> m_newEntityName;
  Handle<UIButton> m_newEntityButton;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  Handle<UIInspector> m_inspector;
  EditorSplitLayout m_splitLayout;
  Handle<UIButton> m_saveButton;
  Handle<UIWorldView> m_preview;
  Handle<UITextField> m_componentType;
  Handle<UIButton> m_addComponentButton;
  Handle<UIButton> m_removeComponentButton;
  Handle<UITreeNode> m_inspectedNode;
  Handle<UITreeNode> m_rootNode;
  Handle<UITreeNode> m_treeNodes[MaxTreeNodes]{};
  YamlNode m_componentFields[MaxTreeNodes]{};
  std::string m_componentNames[MaxTreeNodes];
  YamlNode m_componentGroups[MaxTreeNodes]{};
  const ComponentType *m_componentTypes[MaxTreeNodes]{};
  int m_componentSources[MaxTreeNodes]{};
  std::string_view m_componentKeys[MaxTreeNodes]{};
  int m_treeNodeCount = 0;
  AssetManager *m_assets = nullptr;
  std::unique_ptr<EditorComponentDescriber> m_describer;
  YamlDocument m_document;
  YamlDocument m_parents[YamlHierarchy::MaxDepth];
  int m_parentCount = 0;
  EditorHistory m_history;
  std::string m_openedPath;
  bool m_isModified = false;
  std::string m_discardConfirmationPath;
};
} // namespace zorynth

#endif // __ENTITY_ASSET_EDITOR
