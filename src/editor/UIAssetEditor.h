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

  bool Open(std::string_view path);
  bool Save();
  bool CreateScreen(std::string_view name);
  bool CreateElement(std::string_view name);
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
  template <typename T> Handle<T> FindPart(std::string_view name);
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
  void AddChildNodes(Handle<UITreeNode> parent, YamlNode element,
                     Handle<UIElement> previewElement);
  void RegisterTreeNode(Handle<UITreeNode> node, YamlNode mapping,
                        Handle<UIElement> previewElement);

  Handle<UIScrollView> m_assetList;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  Handle<UIElement> m_preview;
  AssetManager *m_assets = nullptr;
  AssetHandle<UIAsset> m_previewAsset;
  Handle<UITreeNode> m_treeNodes[MaxTreeNodes]{};
  YamlNode m_treeMappings[MaxTreeNodes]{};
  Handle<UIElement> m_treeElements[MaxTreeNodes]{};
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
