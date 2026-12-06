#include "editor/UIAssetEditor.h"
#include "assets/AssetManager.h"
#include "assets/SoftAsset.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIScreen.h"
#include "ui/UIScrollView.h"
#include "ui/UIText.h"
#include "ui/UITreeNode.h"
#include "ui/UITreeView.h"
#include <cstddef>
#include <string>

namespace {
REGISTER_UI_ELEMENT(UIAssetEditor);

constexpr float AssetButtonHeight = 28.f;
constexpr std::string_view NoAssetTitle = "Aucun asset ouvert";
constexpr std::string_view ChildrenKey = "children";
constexpr std::string_view TypeKey = "type";
constexpr std::string_view RootLabel = "racine";
constexpr int MaxChildNodes = static_cast<int>(
    zorynth::UIElement::MaxChildren - zorynth::UITreeNode::FirstChildNodeIndex);

std::string FormatNodeLabel(std::string_view id, zorynth::YamlNode element) {
  std::string label(id);
  if (!element.IsMapping()) {
    return label;
  }
  const zorynth::YamlNode type = element.Find(TypeKey);
  if (type.IsValid() && type.IsScalar()) {
    label += " (" + std::string(type.GetScalar()) + ")";
  }
  return label;
}
} // namespace

bool zorynth::UIAssetEditor::Open(std::string_view path) {
  ClearTree();
  ClearPreview();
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
  ShowPreview();
  return true;
}

zorynth::YamlNode zorynth::UIAssetEditor::GetSelectedMapping() const {
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] == selected) {
      return m_treeMappings[index];
    }
  }
  return {};
}

void zorynth::UIAssetEditor::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_assetCount; index++) {
    if (&m_assetButtons[index].Get() == &button) {
      Open(m_assetPaths[index]);
      return;
    }
  }
}

void zorynth::UIAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<UIScrollView>("asset_list");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_preview = FindPart<UIElement>("preview");
  m_preview.Get().SetInteractive(false);
  m_assets = &context.Assets;
  m_title.Get().SetString(NoAssetTitle);
  ListAssets(context.Assets);
}

template <typename T>
zorynth::Handle<T> zorynth::UIAssetEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("UIAssetEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::UIAssetEditor::ListAssets(AssetManager &assets) {
  for (std::size_t index = 0; index < catalog::UIs.size(); index++) {
    const std::string_view path = catalog::UIs[index]->GetPath();
    if (path.starts_with(EditorAssetFolder)) {
      continue;
    }
    if (m_assetCount >= MaxListedAssets) {
      ShowStatus("Trop d'UI assets : seuls les " +
                 std::to_string(MaxListedAssets) + " premiers sont listés");
      return;
    }
    AddAssetButton(path, assets);
  }
}

void zorynth::UIAssetEditor::AddAssetButton(std::string_view path,
                                            AssetManager &assets) {
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::UiTextButtonUI.GetKey());
  const Handle<UIButton> button =
      layout->Instantiate(m_assetList.Get(), assets).Cast<UIButton>();
  button.Get().SetSize({0.f, AssetButtonHeight});
  button.Get().FindChild<UIText>("label").Get().SetString(path);
  button.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assetButtons[m_assetCount] = button;
  m_assetPaths[m_assetCount] = path;
  m_assetCount++;
}

void zorynth::UIAssetEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}

void zorynth::UIAssetEditor::ClearPreview() {
  UIElement &preview = m_preview.Get();
  for (std::size_t index = 0; index < preview.GetChildCount(); index++) {
    preview.RemoveChild(preview.GetChild(index));
  }
  m_previewAsset.Reset();
}

void zorynth::UIAssetEditor::ShowPreview() {
  const SoftAsset<UIAsset> asset = m_assets->FindByPath<UIAsset>(m_openedPath);
  if (asset.GetKey().IsNull()) {
    ShowStatus("Aperçu impossible : l'asset n'est pas dans le catalogue");
    return;
  }
  m_previewAsset = m_assets->Load(asset.GetKey());
  if (m_previewAsset->HasRootType()) {
    m_previewAsset->Instantiate(m_preview.Get(), *m_assets);
    return;
  }
  UIScreen &screen = m_preview.Get().AddChild<UIScreen>().Get();
  m_previewAsset->ApplyTo(screen, *m_assets);
}

void zorynth::UIAssetEditor::ClearTree() {
  m_tree.Get().Clear();
  for (int index = 0; index < m_treeNodeCount; index++) {
    m_treeNodes[index].Reset();
    m_treeMappings[index] = {};
  }
  m_treeNodeCount = 0;
}

void zorynth::UIAssetEditor::BuildTree() {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de l'asset n'est pas un mapping");
    return;
  }
  const Handle<UITreeNode> rootNode =
      m_tree.Get().AddNode(FormatNodeLabel(RootLabel, root));
  RegisterTreeNode(rootNode, root);
  AddChildNodes(rootNode, root);
}

void zorynth::UIAssetEditor::AddChildNodes(Handle<UITreeNode> parent,
                                           YamlNode element) {
  const YamlNode children = element.Find(ChildrenKey);
  if (!children.IsValid()) {
    return;
  }
  if (!children.IsMapping()) {
    ShowStatus(children.FormatError("'children' n'est pas un mapping"));
    return;
  }
  for (int index = 0; index < children.GetCount(); index++) {
    if (index >= MaxChildNodes || m_treeNodeCount >= MaxTreeNodes) {
      ShowStatus("Arbre tronqué : trop d'éléments à afficher");
      return;
    }
    const YamlNode child = children.GetValue(index);
    const Handle<UITreeNode> node = parent.Get().AddNode(
        FormatNodeLabel(children.GetKey(index).GetScalar(), child));
    if (child.IsMapping()) {
      RegisterTreeNode(node, child);
      AddChildNodes(node, child);
    }
  }
}

void zorynth::UIAssetEditor::RegisterTreeNode(Handle<UITreeNode> node,
                                              YamlNode mapping) {
  m_treeNodes[m_treeNodeCount] = node;
  m_treeMappings[m_treeNodeCount] = mapping;
  m_treeNodeCount++;
}
