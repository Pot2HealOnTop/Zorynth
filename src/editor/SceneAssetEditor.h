#ifndef __SCENE_ASSET_EDITOR
#define __SCENE_ASSET_EDITOR

#include "assets/SceneAsset.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "editor/EditorHistory.h"
#include "editor/EditorSplitLayout.h"
#include "ui/IUIButtonListener.h"
#include "ui/IUIContextMenuListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
namespace action {
class UI;
}
struct ComponentType;
class AssetManager;
class EditorAssetList;
class EditorComponentDescriber;
class EntityAsset;
class UIContextMenu;
class UIInspector;
class UIText;
class UITextField;
class UITreeNode;
class UITreeView;
class UIWorldView;

class SceneAssetEditor : public UIElement,
                         public IUIButtonListener,
                         public IUIContextMenuListener,
                         public FatalListener {
public:
  static constexpr int MaxTreeNodes = SceneAsset::MaxEntities;
  static constexpr int MaxComponentNodes = static_cast<int>(MaxChildren);

  SceneAssetEditor();
  ~SceneAssetEditor() override;

  bool Open(std::string_view path);
  bool AddEntity(std::string_view id, std::string_view assetPath);
  bool AddFolder(std::string_view id);
  bool RemoveSelectedEntity();
  bool AddComponentToSelected(std::string_view type);
  bool RemoveSelectedComponent();
  bool ConvertSelectedToAsset(std::string_view name);
  bool CopySelectedEntity();
  bool CutSelectedEntity();
  bool PasteEntity();
  bool PasteEntityAsChild();
  bool PasteEntityIntoSelection();
  bool DuplicateSelectedEntity();
  bool RenameSelectedEntity(std::string_view id);
  bool Save();
  bool IsOpen() const { return !m_openedPath.empty(); }
  bool IsModified() const { return m_isModified; }
  std::string_view GetOpenedPath() const { return m_openedPath; }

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
  enum class ContextAction {
    Copy,
    Cut,
    Paste,
    PasteAsChild,
    Duplicate,
    Rename,
    Remove,
    RemoveComponent,
    ConvertToAsset
  };
  static constexpr int MaxContextActions = 9;

  template <typename T> Handle<T> FindPart(std::string_view name);
  Handle<UITreeNode> FindPreviewNodeAt(sf::Vector2f point) const;
  void AddContextAction(UIContextMenu &menu, std::string_view label,
                        ContextAction action);
  bool InsertEntity(YamlNode group, std::string_view baseId,
                    const std::string &text);
  void RenameDuplicatedChildIds(YamlNode entity);
  std::string FindFreeEntityId(std::string_view base) const;
  void ListAssets(AssetManager &assets);
  bool ListAsset(std::string_view path, AssetManager &assets);
  void ShowStatus(std::string_view message);
  void SetupSplitLayout();
  void SuggestEntityAssets();
  void SuggestComponentTypes();
  void BuildTree();
  void ClearTree();
  void RebuildTree();
  int FindEntityNodeIndex(std::string_view id) const;
  bool CheckNewId(std::string_view id);
  YamlNode FindTargetGroup();
  YamlNode FindOrAddChildGroup(YamlNode owner, std::string_view key);
  std::string FindPastedBaseId(const std::string &text) const;
  void SelectAdded(std::string_view id, std::string_view message);
  void ListComponents();
  void ClearComponents();
  void AddComponentNodes(YamlNode components, std::string_view groupKey,
                         std::string_view labelSuffix);
  void AddAssetComponentNodes(YamlNode description);
  int FindComponentNodeIndex(std::string_view name,
                             std::string_view groupKey) const;
  int FindSelectedComponentIndex() const;
  void RelistComponents(std::string_view componentToSelect);
  void SelectPendingComponent();
  void InspectComponent(int index);
  void Reopen();
  void ShowPreview(const std::string &path);
  void SelectPickedEntity();
  YamlNode FindOrAddTransformDescription(const std::string &id);
  void ApplyMovedEntity();
  void ApplyRotatedEntity();
  void ApplyScaledEntity();
  void RefreshInspectedComponent();
  void MarkModified();
  void RefreshPendingPreview();
  void RefreshModified();
  void RequestOpen(std::string_view path);
  void RemoveEmptyOverrides(YamlNode entities);
  void RemoveEmptyInheritedComponents(YamlNode description,
                                      std::string_view groupKey,
                                      const EntityAsset &asset);
  int FindSelectedNodeIndex() const;
  bool AddEntityNodes(Handle<UITreeNode> parent, YamlNode entities);
  Handle<UITreeNode> AddNode(Handle<UITreeNode> parent, std::string_view label);

  Handle<EditorAssetList> m_assetList;
  Handle<UITextField> m_search;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  Handle<UITreeView> m_componentTree;
  Handle<UIInspector> m_inspector;
  EditorSplitLayout m_splitLayout;
  Handle<UIWorldView> m_preview;
  Handle<UITreeNode> m_listedEntityNode;
  Handle<UITreeNode> m_inspectedComponentNode;
  Handle<UITreeNode> m_componentNodes[MaxComponentNodes]{};
  std::string m_componentNames[MaxComponentNodes];
  std::string_view m_componentGroupKeys[MaxComponentNodes]{};
  int m_componentNodeCount = 0;
  YamlNode m_listedDescription;
  std::unique_ptr<EditorComponentDescriber> m_describer;
  Handle<UITextField> m_entityId;
  ContextAction m_contextActions[MaxContextActions]{};
  int m_contextActionCount = 0;
  std::string m_copiedId;
  std::string m_copiedText;
  Handle<UITextField> m_entityAsset;
  Handle<UITextField> m_componentType;
  std::string m_pendingComponentSelection;
  Handle<UIButton> m_addEntityButton;
  Handle<UIButton> m_addFolderButton;
  Handle<UIButton> m_removeEntityButton;
  Handle<UIButton> m_saveButton;
  Handle<UITreeNode> m_treeNodes[MaxTreeNodes]{};
  std::string m_entityIds[MaxTreeNodes];
  YamlNode m_entityGroups[MaxTreeNodes]{};
  YamlNode m_entityDescriptions[MaxTreeNodes]{};
  bool m_isFolder[MaxTreeNodes]{};
  int m_treeNodeCount = 0;
  AssetManager *m_assets = nullptr;
  YamlDocument m_document;
  EditorHistory m_history;
  std::string m_openedPath;
  bool m_isModified = false;
  bool m_hasPendingPreview = false;
  sf::Clock m_pendingPreviewClock;
  std::string m_discardConfirmationPath;
};
} // namespace zorynth

#endif // __SCENE_ASSET_EDITOR
