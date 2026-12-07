#include "editor/SceneAssetEditor.h"
#include "assets/AssetManager.h"
#include "assets/SceneAsset.h"
#include "assets/SoftAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "editor/EditorAssetList.h"
#include "generated/AssetCatalog.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "ui/UITreeNode.h"
#include "ui/UITreeView.h"
#include <cstddef>
#include <string>

namespace {
REGISTER_UI_ELEMENT(SceneAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucune scène ouverte";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view SceneExtension = ".scene.yaml";
} // namespace

bool zorynth::SceneAssetEditor::Open(std::string_view path) {
  m_tree.Get().Clear();
  if (!m_document.TryLoad(path)) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus(m_document.GetError());
    return false;
  }
  m_openedPath = path;
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  BuildTree();
  return true;
}

void zorynth::SceneAssetEditor::OnButtonPressed(UIButton &button) {
  const std::string_view path = m_assetList.Get().FindPath(button);
  if (!path.empty()) {
    Open(path);
  }
}

void zorynth::SceneAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_title.Get().SetString(NoAssetTitle);
  ListAssets(context.Assets);
}

void zorynth::SceneAssetEditor::OnUpdate(const GameContext &) {
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
}

template <typename T>
zorynth::Handle<T> zorynth::SceneAssetEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("SceneAssetEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::SceneAssetEditor::ListAssets(AssetManager &assets) {
  for (std::size_t index = 0; index < catalog::Scenes.size(); index++) {
    if (!ListAsset(catalog::Scenes[index]->GetPath(), assets)) {
      return;
    }
  }
  assets.RegisterUnlistedFiles<SceneAsset>(AssetFolder, SceneExtension);
  for (std::size_t index = 0; index < assets.GetRuntimeFileCount(); index++) {
    const std::string_view path = assets.GetRuntimeFile(index);
    if (!assets.FindByPath<SceneAsset>(path).GetKey().IsNull() &&
        !ListAsset(path, assets)) {
      return;
    }
  }
}

bool zorynth::SceneAssetEditor::ListAsset(std::string_view path,
                                          AssetManager &assets) {
  if (m_assetList.Get().IsFull()) {
    ShowStatus("Trop de scènes : seules les " +
               std::to_string(EditorAssetList::MaxAssets) +
               " premières sont listées");
    return false;
  }
  m_assetList.Get().AddAsset(path, assets, HandleOf<ZObject>(*this));
  return true;
}

void zorynth::SceneAssetEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}

void zorynth::SceneAssetEditor::BuildTree() {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de la scène n'est pas un mapping");
    return;
  }
  const YamlNode entities = root.Find(SceneAsset::EntitiesKey);
  if (entities.IsValid()) {
    AddEntityNodes({}, entities);
  }
}

bool zorynth::SceneAssetEditor::AddEntityNodes(Handle<UITreeNode> parent,
                                               YamlNode entities) {
  if (!entities.IsMapping()) {
    ShowStatus(entities.FormatError("les entités ne sont pas un mapping"));
    return false;
  }
  for (int index = 0; index < entities.GetCount(); index++) {
    const Handle<UITreeNode> node =
        AddNode(parent, entities.GetKey(index).GetScalar());
    if (!node.IsValid()) {
      ShowStatus("Arbre tronqué : trop d'entités à afficher");
      return false;
    }
    const YamlNode description = entities.GetValue(index);
    const YamlNode children = description.IsMapping()
                                  ? description.Find(SceneAsset::ChildrenKey)
                                  : YamlNode{};
    if (children.IsValid() && !AddEntityNodes(node, children)) {
      return false;
    }
  }
  return true;
}

zorynth::Handle<zorynth::UITreeNode>
zorynth::SceneAssetEditor::AddNode(Handle<UITreeNode> parent,
                                   std::string_view label) {
  if (!parent.IsValid()) {
    if (m_tree.Get().GetChildCount() >= MaxChildren) {
      return {};
    }
    return m_tree.Get().AddNode(label);
  }
  if (parent.Get().GetChildCount() >= MaxChildren) {
    return {};
  }
  return parent.Get().AddNode(label);
}
