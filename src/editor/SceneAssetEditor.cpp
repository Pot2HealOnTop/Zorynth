#include "editor/SceneAssetEditor.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/EntityAsset.h"
#include "assets/SceneAsset.h"
#include "assets/SoftAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "editor/EditorAssetList.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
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
constexpr std::string_view DefaultComponent = "Transform";
constexpr std::string_view FolderValue = "true";
constexpr std::string_view FolderLabelSuffix = "/";

bool HasEntityId(zorynth::YamlNode entities, std::string_view id) {
  if (!entities.IsValid() || !entities.IsMapping()) {
    return false;
  }
  for (int index = 0; index < entities.GetCount(); index++) {
    if (entities.GetKey(index).GetScalar() == id) {
      return true;
    }
    const zorynth::YamlNode description = entities.GetValue(index);
    if (description.IsMapping() &&
        HasEntityId(description.Find(zorynth::SceneAsset::ChildrenKey), id)) {
      return true;
    }
  }
  return false;
}
} // namespace

bool zorynth::SceneAssetEditor::Open(std::string_view path) {
  ClearTree();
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

bool zorynth::SceneAssetEditor::AddEntity(std::string_view id,
                                          std::string_view assetPath) {
  if (!CheckNewId(id)) {
    return false;
  }
  if (!assetPath.empty() &&
      m_assets->FindByPath<EntityAsset>(assetPath).GetKey().IsNull()) {
    ShowStatus("Entity asset inconnu : '" + std::string(assetPath) + "'");
    return false;
  }
  const YamlNode group = FindTargetGroup();
  if (!group.IsValid()) {
    return false;
  }
  const YamlNode entity = m_document.AddMapping(group, id);
  if (!assetPath.empty()) {
    m_document.SetScalarValue(entity, SceneAsset::EntityKey, assetPath);
  }
  const YamlNode components =
      m_document.AddMapping(entity, SceneAsset::ComponentsKey);
  m_document.AddMapping(components, DefaultComponent);
  SelectAdded(id, "Ajoutée, non sauvegardée : ");
  return true;
}

bool zorynth::SceneAssetEditor::AddFolder(std::string_view id) {
  if (!CheckNewId(id)) {
    return false;
  }
  const YamlNode group = FindTargetGroup();
  if (!group.IsValid()) {
    return false;
  }
  const YamlNode folder = m_document.AddMapping(group, id);
  m_document.SetScalarValue(folder, SceneAsset::FolderKey, FolderValue);
  SelectAdded(id, "Dossier ajouté, non sauvegardé : ");
  return true;
}

bool zorynth::SceneAssetEditor::RemoveSelectedEntity() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'entity à supprimer dans l'arbre");
    return false;
  }
  const std::string id = m_entityIds[index];
  m_document.RemoveKey(m_entityGroups[index], id);
  RebuildTree();
  ShowStatus("Supprimée avec ses enfants, non sauvegardée : " + id);
  return true;
}

void zorynth::SceneAssetEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_addEntityButton.Get()) {
    AddEntity(m_entityId.Get().GetTypedString(),
              m_entityAsset.Get().GetTypedString());
    return;
  }
  if (&button == &m_addFolderButton.Get()) {
    AddFolder(m_entityId.Get().GetTypedString());
    return;
  }
  if (&button == &m_removeEntityButton.Get()) {
    RemoveSelectedEntity();
    return;
  }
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
  m_entityId = FindPart<UITextField>("entity_id");
  m_entityAsset = FindPart<UITextField>("entity_asset");
  m_addEntityButton = FindPart<UIButton>("add_entity");
  m_addEntityButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_addFolderButton = FindPart<UIButton>("add_folder");
  m_addFolderButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_removeEntityButton = FindPart<UIButton>("remove_entity");
  m_removeEntityButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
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
    const std::string_view id = entities.GetKey(index).GetScalar();
    const YamlNode description = entities.GetValue(index);
    const bool isFolder = SceneAsset::IsFolder(description);
    const std::string label =
        isFolder ? std::string(id) + std::string(FolderLabelSuffix)
                 : std::string(id);
    const Handle<UITreeNode> node = m_treeNodeCount < MaxTreeNodes
                                        ? AddNode(parent, label)
                                        : Handle<UITreeNode>{};
    if (!node.IsValid()) {
      ShowStatus("Arbre tronqué : trop d'entités à afficher");
      return false;
    }
    m_treeNodes[m_treeNodeCount] = node;
    m_entityIds[m_treeNodeCount] = id;
    m_entityGroups[m_treeNodeCount] = entities;
    m_entityDescriptions[m_treeNodeCount] = description;
    m_isFolder[m_treeNodeCount] = isFolder;
    m_treeNodeCount++;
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

void zorynth::SceneAssetEditor::ClearTree() {
  m_tree.Get().Clear();
  for (int index = 0; index < m_treeNodeCount; index++) {
    m_treeNodes[index].Reset();
    m_entityIds[index].clear();
    m_entityGroups[index] = {};
    m_entityDescriptions[index] = {};
    m_isFolder[index] = false;
  }
  m_treeNodeCount = 0;
}

void zorynth::SceneAssetEditor::RebuildTree() {
  ClearTree();
  BuildTree();
}

int zorynth::SceneAssetEditor::FindEntityNodeIndex(std::string_view id) const {
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_entityIds[index] == id) {
      return index;
    }
  }
  return -1;
}

int zorynth::SceneAssetEditor::FindSelectedNodeIndex() const {
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] == selected) {
      return index;
    }
  }
  return -1;
}

bool zorynth::SceneAssetEditor::CheckNewId(std::string_view id) {
  if (!IsOpen()) {
    ShowStatus("Ouvrez une scène avant d'y ajouter quelque chose");
    return false;
  }
  if (!IsValidAssetName(id)) {
    ShowStatus("Identifiant invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de la scène n'est pas un mapping");
    return false;
  }
  if (HasEntityId(root.Find(SceneAsset::EntitiesKey), id)) {
    ShowStatus("L'identifiant '" + std::string(id) + "' est déjà utilisé");
    return false;
  }
  return true;
}

zorynth::YamlNode zorynth::SceneAssetEditor::FindTargetGroup() {
  const int selected = FindSelectedNodeIndex();
  const bool isInFolder = selected >= 0 && m_isFolder[selected];
  const YamlNode owner =
      isInFolder ? m_entityDescriptions[selected] : m_document.GetRoot();
  const std::string_view key =
      isInFolder ? SceneAsset::ChildrenKey : SceneAsset::EntitiesKey;
  const YamlNode group = owner.Find(key);
  if (!group.IsValid()) {
    return m_document.AddMapping(owner, key);
  }
  if (!group.IsMapping()) {
    ShowStatus(
        group.FormatError("'" + std::string(key) + "' n'est pas un mapping"));
    return {};
  }
  return group;
}

void zorynth::SceneAssetEditor::SelectAdded(std::string_view id,
                                            std::string_view message) {
  RebuildTree();
  const int index = FindEntityNodeIndex(id);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
  ShowStatus(std::string(message) + std::string(id));
}
