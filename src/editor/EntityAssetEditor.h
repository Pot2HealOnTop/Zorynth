#ifndef __ENTITY_ASSET_EDITOR
#define __ENTITY_ASSET_EDITOR

#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class EditorAssetList;
class UIText;
class UITextField;
class UITreeNode;
class UITreeView;

class EntityAssetEditor : public UIElement, public IUIButtonListener {
public:
  bool Open(std::string_view path);
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }
  YamlDocument &GetDocument() { return m_document; }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListAssets(AssetManager &assets);
  bool ListAsset(std::string_view path, AssetManager &assets);
  void ShowStatus(std::string_view message);
  void BuildTree();
  void AddComponentNodes(Handle<UITreeNode> rootNode, YamlNode root,
                         std::string_view key, std::string_view labelSuffix);

  Handle<EditorAssetList> m_assetList;
  Handle<UITextField> m_search;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UITreeView> m_tree;
  YamlDocument m_document;
  std::string m_openedPath;
};
} // namespace zorynth

#endif // __ENTITY_ASSET_EDITOR
