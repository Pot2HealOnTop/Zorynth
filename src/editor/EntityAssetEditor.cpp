#include "editor/EntityAssetEditor.h"
#include "assets/AssetManager.h"
#include "assets/ComponentLayers.h"
#include "assets/EntityAsset.h"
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
REGISTER_UI_ELEMENT(EntityAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucune entity ouverte";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view EntityExtension = ".entity.yaml";
constexpr std::string_view RootLabel = "racine";
constexpr std::string_view DebugLabelSuffix = " (debug)";
} // namespace

bool zorynth::EntityAssetEditor::Open(std::string_view path) {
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

void zorynth::EntityAssetEditor::OnButtonPressed(UIButton &button) {
  const std::string_view path = m_assetList.Get().FindPath(button);
  if (!path.empty()) {
    Open(path);
  }
}

void zorynth::EntityAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_title.Get().SetString(NoAssetTitle);
  ListAssets(context.Assets);
}

void zorynth::EntityAssetEditor::OnUpdate(const GameContext &) {
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
}

template <typename T>
zorynth::Handle<T> zorynth::EntityAssetEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("EntityAssetEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::EntityAssetEditor::ListAssets(AssetManager &assets) {
  for (std::size_t index = 0; index < catalog::Entities.size(); index++) {
    if (!ListAsset(catalog::Entities[index]->GetPath(), assets)) {
      return;
    }
  }
  assets.RegisterUnlistedFiles<EntityAsset>(AssetFolder, EntityExtension);
  for (std::size_t index = 0; index < assets.GetRuntimeFileCount(); index++) {
    const std::string_view path = assets.GetRuntimeFile(index);
    if (!assets.FindByPath<EntityAsset>(path).GetKey().IsNull() &&
        !ListAsset(path, assets)) {
      return;
    }
  }
}

bool zorynth::EntityAssetEditor::ListAsset(std::string_view path,
                                           AssetManager &assets) {
  if (m_assetList.Get().IsFull()) {
    ShowStatus("Trop d'entity assets : seuls les " +
               std::to_string(EditorAssetList::MaxAssets) +
               " premiers sont listés");
    return false;
  }
  m_assetList.Get().AddAsset(path, assets, HandleOf<ZObject>(*this));
  return true;
}

void zorynth::EntityAssetEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}

void zorynth::EntityAssetEditor::BuildTree() {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de l'entity n'est pas un mapping");
    return;
  }
  const Handle<UITreeNode> rootNode = m_tree.Get().AddNode(RootLabel);
  AddComponentNodes(rootNode, root, EntityAsset::ComponentsKey, "");
  AddComponentNodes(rootNode, root, ComponentLayers::DebugComponentsKey,
                    DebugLabelSuffix);
}

void zorynth::EntityAssetEditor::AddComponentNodes(
    Handle<UITreeNode> rootNode, YamlNode root, std::string_view key,
    std::string_view labelSuffix) {
  const YamlNode components = root.Find(key);
  if (!components.IsValid()) {
    return;
  }
  if (!components.IsMapping()) {
    ShowStatus(components.FormatError("'" + std::string(key) +
                                      "' n'est pas un mapping"));
    return;
  }
  for (int index = 0; index < components.GetCount(); index++) {
    if (rootNode.Get().GetChildCount() >= MaxChildren) {
      ShowStatus("Arbre tronqué : trop de components à afficher");
      return;
    }
    rootNode.Get().AddNode(std::string(components.GetKey(index).GetScalar()) +
                           std::string(labelSuffix));
  }
}
