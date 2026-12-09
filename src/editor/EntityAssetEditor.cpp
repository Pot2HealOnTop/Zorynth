#include "editor/EntityAssetEditor.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/ComponentLayers.h"
#include "assets/EntityAsset.h"
#include "assets/SoftAsset.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "editor/EditorAssetList.h"
#include "editor/EditorClipboard.h"
#include "editor/EditorComponentDescriber.h"
#include "editor/EditorFiles.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIContextMenu.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UISplitter.h"
#include "ui/UISuggestionList.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "ui/UITreeNode.h"
#include "ui/UITreeView.h"
#include "ui/UIWorldView.h"
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

namespace {
enum ContextAction { CopyAction, PasteAction, RemoveAction };
REGISTER_UI_ELEMENT(EntityAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucune entity ouverte";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view EntityExtension = ".entity.yaml";
constexpr std::string_view RootLabel = "racine";
constexpr std::string_view DebugLabelSuffix = " (debug)";
constexpr std::string_view InheritedLabelSuffix = " (hérité)";
constexpr std::string_view OverriddenLabelSuffix = " (surchargé)";
constexpr std::string_view BackupExtension = ".backup";
constexpr std::string_view EntityFolder = "assets/entities/";
constexpr std::string_view NewEntityContent = "components:\n  Transform: {}\n";

void RemoveGroupIfEmpty(zorynth::YamlDocument &document, zorynth::YamlNode root,
                        std::string_view key) {
  const zorynth::YamlNode components = root.Find(key);
  if (components.IsValid() && components.IsMapping() &&
      components.GetCount() == 0) {
    document.RemoveKey(root, key);
  }
}

bool HasComponent(zorynth::YamlNode root, std::string_view key,
                  std::string_view type) {
  const zorynth::YamlNode components = root.Find(key);
  return components.IsValid() && components.IsMapping() &&
         components.Find(type).IsValid();
}
} // namespace

zorynth::EntityAssetEditor::EntityAssetEditor() = default;

zorynth::EntityAssetEditor::~EntityAssetEditor() = default;

bool zorynth::EntityAssetEditor::Open(std::string_view path) {
  ClearTree();
  const bool isOtherAsset = path != m_openedPath;
  if (isOtherAsset) {
    m_tree.Get().ForgetCollapsed();
  }
  if (!m_document.TryLoad(path)) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus(m_document.GetError());
    m_preview.Get().ShowEntity({});
    return false;
  }
  m_openedPath = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  m_discardConfirmationPath.clear();
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  BuildTree();
  ShowPreview();
  if (isOtherAsset) {
    m_history.Reset(m_document.Format());
  }
  return true;
}

void zorynth::EntityAssetEditor::ShowPreview() {
  const AssetKey<EntityAsset> key =
      m_assets->FindByPath<EntityAsset>(m_openedPath).GetKey();
  if (key.IsNull()) {
    m_preview.Get().ShowEntity({});
    return;
  }
  m_preview.Get().ShowEntity(m_assets->Reload(key));
}

bool zorynth::EntityAssetEditor::Save() {
  RefreshModified();
  if (!IsOpen()) {
    ShowStatus("Aucune entity ouverte à sauvegarder");
    return false;
  }
  std::string original;
  if (!ReadFile(m_openedPath, original)) {
    ShowStatus("Sauvegarde impossible : '" + m_openedPath + "' illisible");
    return false;
  }
  if (!m_document.TrySave(m_openedPath)) {
    ShowStatus(m_document.GetError());
    return false;
  }
  std::string error;
  if (!ValidateAssets(error)) {
    WriteFile(m_openedPath, original);
    ShowStatus("Sauvegarde annulée, entity invalide : " + error);
    return false;
  }
  Reopen();
  ShowStatus("Sauvegardé");
  return true;
}

bool zorynth::EntityAssetEditor::CreateEntity(std::string_view name) {
  if (!IsValidAssetName(name)) {
    ShowStatus("Nom invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  const std::string path = std::string(EntityFolder) + std::string(name) +
                           std::string(EntityExtension);
  std::error_code existsError;
  if (std::filesystem::exists(path, existsError) ||
      !m_assets->FindByPath<EntityAsset>(path).GetKey().IsNull()) {
    ShowStatus("'" + path + "' existe déjà");
    return false;
  }
  if (m_assetList.Get().IsFull()) {
    ShowStatus("Trop d'entity assets listés : création impossible");
    return false;
  }
  if (!WriteFile(path, std::string(NewEntityContent))) {
    ShowStatus("Création impossible : '" + path + "' non inscriptible");
    return false;
  }
  const SoftAsset<EntityAsset> asset =
      m_assets->RegisterFile<EntityAsset>(path);
  m_assetList.Get().AddAsset(m_assets->GetPath(asset.GetKey()), *m_assets,
                             HandleOf<ZObject>(*this));
  m_search.Get().SetString("");
  RequestOpen(path);
  if (IsOpen() && m_openedPath == path) {
    ShowStatus("Créée : " + path);
  }
  return true;
}

void zorynth::EntityAssetEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_saveButton.Get()) {
    Save();
    return;
  }
  if (&button == &m_newEntityButton.Get()) {
    CreateEntity(m_newEntityName.Get().GetTypedString());
    return;
  }
  if (&button == &m_addComponentButton.Get()) {
    AddComponent(m_componentType.Get().GetTypedString());
    return;
  }
  if (&button == &m_removeComponentButton.Get()) {
    RemoveSelectedComponent();
    return;
  }
  const std::string_view path = m_assetList.Get().FindPath(button);
  if (!path.empty()) {
    RequestOpen(path);
  }
}

void zorynth::EntityAssetEditor::OnFatal() {
  const bool hasPendingChange =
      m_inspector.IsValid() && m_inspector.Get().ConsumeChange();
  if (!IsOpen() || (!m_isModified && !hasPendingChange)) {
    return;
  }
  const std::string backupPath = m_openedPath + std::string(BackupExtension);
  if (m_document.TrySave(backupPath)) {
    std::fprintf(stderr,
                 "[zorynth] modifications non sauvegardées écrites "
                 "dans %s\n",
                 backupPath.c_str());
  } else {
    std::fprintf(stderr, "[zorynth] sauvegarde de secours impossible : %s\n",
                 m_document.GetError().c_str());
  }
}

void zorynth::EntityAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_search = FindPart<UITextField>("search");
  m_newEntityName = FindPart<UITextField>("new_entity_name");
  m_newEntityButton = FindPart<UIButton>("new_entity");
  m_newEntityButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_inspector = FindPart<UIInspector>("inspector");
  m_saveButton = FindPart<UIButton>("save");
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_preview = FindPart<UIWorldView>("preview");
  m_componentType = FindPart<UITextField>("component_type");
  m_addComponentButton = FindPart<UIButton>("add_component");
  m_addComponentButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_removeComponentButton = FindPart<UIButton>("remove_component");
  m_removeComponentButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
  m_describer = std::make_unique<EditorComponentDescriber>(context.Assets);
  m_title.Get().SetString(NoAssetTitle);
  SetupSplitLayout();
  ListAssets(context.Assets);
}

void zorynth::EntityAssetEditor::SetupSplitLayout() {
  m_splitLayout.SetSplitters(FindPart<UISplitter>("sidebar_splitter"),
                             FindPart<UISplitter>("inspector_splitter"),
                             FindPart<UISplitter>("list_splitter"));
  m_splitLayout.AddPart(FindPart<UIElement>("sidebar"),
                        EditorSplitLayout::Role::Sidebar);
  m_splitLayout.AddPart(m_title, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_status, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(FindPart<UIElement>("preview_frame"),
                        EditorSplitLayout::Role::Center);
  m_splitLayout.AddPart(m_inspector, EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(FindPart<UIElement>("component_tools"),
                        EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(m_assetList, EditorSplitLayout::Role::List);
  m_splitLayout.AddPart(m_tree, EditorSplitLayout::Role::BelowList);
}

void zorynth::EntityAssetEditor::HandleShortcuts(const action::UI &actions) {
  if (actions.Save.IsPressedThisFrame()) {
    Save();
  }
  if (HasDescendantCapturingKeyboard()) {
    return;
  }
  if (actions.Undo.IsPressedThisFrame()) {
    UndoChange();
  }
  if (actions.Redo.IsPressedThisFrame()) {
    RedoChange();
  }
}

void zorynth::EntityAssetEditor::RecordHistory(const action::UI &actions) {
  const bool isEditing =
      actions.Click.GetValue() || HasDescendantCapturingKeyboard();
  if (IsOpen() && IsVisibleInHierarchy() && !isEditing) {
    m_history.Record(m_document.Format());
  }
}

bool zorynth::EntityAssetEditor::UndoChange() {
  std::string text;
  if (!m_history.Undo(text)) {
    ShowStatus("Rien à annuler");
    return false;
  }
  RestoreText(text);
  ShowStatus("Annulé, non sauvegardé");
  return true;
}

bool zorynth::EntityAssetEditor::RedoChange() {
  std::string text;
  if (!m_history.Redo(text)) {
    ShowStatus("Rien à rétablir");
    return false;
  }
  RestoreText(text);
  ShowStatus("Rétabli, non sauvegardé");
  return true;
}

void zorynth::EntityAssetEditor::RestoreText(const std::string &text) {
  const int selectedIndex = FindSelectedNodeIndex();
  ClearTree();
  if (!m_document.TryLoadText(text)) {
    ShowStatus(m_document.GetError());
    return;
  }
  BuildTree();
  if (selectedIndex >= 0 && selectedIndex < m_treeNodeCount) {
    m_tree.Get().Select(m_treeNodes[selectedIndex]);
  }
  m_isModified = true;
}

void zorynth::EntityAssetEditor::OnUpdate(const GameContext &context) {
  const action::UI &actions = context.Input.GetUIActionMap();
  if (IsVisibleInHierarchy()) {
    HandleShortcuts(actions);
  }
  m_splitLayout.Apply(GetRect().size.x,
                      EditorSplitLayout::DefaultMinCenterWidth);
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
  RefreshModified();
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  if (selected != m_inspectedNode) {
    m_inspectedNode = selected;
    InspectSelection();
  }
  SuggestComponentTypes();
  RecordHistory(actions);
}

void zorynth::EntityAssetEditor::SuggestComponentTypes() {
  const Handle<UISuggestionList> opened =
      UISuggestionList::OpenWhileEditing(*this, m_componentType);
  if (opened.IsValid()) {
    for (int index = 0; index < ComponentRegistry::GetCount(); index++) {
      opened.Get().AddSuggestion(ComponentRegistry::Get(index).Name);
    }
    return;
  }
  const Handle<UISuggestionList> suggestions =
      UISuggestionList::FindFrom(*this);
  if (suggestions.IsValid() &&
      suggestions.Get().ConsumePick(m_componentType.Get())) {
    AddComponent(m_componentType.Get().GetString());
  }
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
  LoadParents();
  const Handle<UITreeNode> rootNode = m_tree.Get().AddNode(RootLabel);
  m_rootNode = rootNode;
  AddComponentNodes(rootNode, root, EntityAsset::ComponentsKey, "");
  AddComponentNodes(rootNode, root, ComponentLayers::DebugComponentsKey,
                    DebugLabelSuffix);
  AddInheritedComponentNodes(rootNode, EntityAsset::ComponentsKey, "");
  AddInheritedComponentNodes(rootNode, ComponentLayers::DebugComponentsKey,
                             DebugLabelSuffix);
}

void zorynth::EntityAssetEditor::LoadParents() {
  m_parentCount = 0;
  YamlNode parent = m_document.GetRoot().Find(YamlHierarchy::ParentKey);
  while (parent.IsValid()) {
    if (!parent.IsScalar()) {
      ShowStatus(parent.FormatError("'parent' n'est pas un chemin"));
      return;
    }
    if (m_parentCount >= YamlHierarchy::MaxDepth) {
      ShowStatus("Héritage trop profond : parents ignorés au-delà de " +
                 std::to_string(YamlHierarchy::MaxDepth));
      return;
    }
    YamlDocument &document = m_parents[m_parentCount];
    if (!document.TryLoad(parent.GetScalar())) {
      ShowStatus("Parent illisible : " + document.GetError());
      return;
    }
    m_parentCount++;
    const YamlNode root = document.GetRoot();
    parent = root.IsValid() && root.IsMapping()
                 ? root.Find(YamlHierarchy::ParentKey)
                 : YamlNode{};
  }
}

bool zorynth::EntityAssetEditor::IsInParents(std::string_view key,
                                             std::string_view type) const {
  for (int index = 0; index < m_parentCount; index++) {
    const YamlNode root = m_parents[index].GetRoot();
    if (root.IsValid() && root.IsMapping() && HasComponent(root, key, type)) {
      return true;
    }
  }
  return false;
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
    const std::string_view name = components.GetKey(index).GetScalar();
    const std::string_view overridden =
        IsInParents(key, name) ? OverriddenLabelSuffix : "";
    const std::string label =
        std::string(name) + std::string(overridden) + std::string(labelSuffix);
    if (!AddComponentNode(rootNode, components, index, label, OwnDocument,
                          key)) {
      return;
    }
  }
}

void zorynth::EntityAssetEditor::AddInheritedComponentNodes(
    Handle<UITreeNode> rootNode, std::string_view key,
    std::string_view labelSuffix) {
  const YamlNode ownRoot = m_document.GetRoot();
  for (int source = 0; source < m_parentCount; source++) {
    const YamlNode root = m_parents[source].GetRoot();
    const YamlNode components =
        root.IsValid() && root.IsMapping() ? root.Find(key) : YamlNode{};
    if (!components.IsValid() || !components.IsMapping()) {
      continue;
    }
    for (int index = 0; index < components.GetCount(); index++) {
      const std::string_view name = components.GetKey(index).GetScalar();
      if (HasComponent(ownRoot, key, name) ||
          FindComponentNodeIndex(name) >= 0) {
        continue;
      }
      const std::string label = std::string(name) +
                                std::string(InheritedLabelSuffix) +
                                std::string(labelSuffix);
      if (!AddComponentNode(rootNode, components, index, label, source, key)) {
        return;
      }
    }
  }
}

bool zorynth::EntityAssetEditor::AddComponentNode(
    Handle<UITreeNode> rootNode, YamlNode components, int index,
    std::string_view label, int source, std::string_view key) {
  if (rootNode.Get().GetChildCount() >= MaxChildren ||
      m_treeNodeCount >= MaxTreeNodes) {
    ShowStatus("Arbre tronqué : trop de components à afficher");
    return false;
  }
  const std::string_view name = components.GetKey(index).GetScalar();
  m_treeNodes[m_treeNodeCount] = rootNode.Get().AddNode(label);
  m_componentFields[m_treeNodeCount] = components.GetValue(index);
  m_componentNames[m_treeNodeCount] = name;
  m_componentGroups[m_treeNodeCount] = components;
  m_componentTypes[m_treeNodeCount] = ComponentRegistry::Find(name);
  m_componentSources[m_treeNodeCount] = source;
  m_componentKeys[m_treeNodeCount] = key;
  m_treeNodeCount++;
  return true;
}

bool zorynth::EntityAssetEditor::IsInherited(int index) const {
  return m_componentSources[index] != OwnDocument;
}

const zorynth::YamlDocument &
zorynth::EntityAssetEditor::GetSourceDocument(int index) const {
  return IsInherited(index) ? m_parents[m_componentSources[index]] : m_document;
}

void zorynth::EntityAssetEditor::ClearTree() {
  m_tree.Get().Clear();
  m_inspector.Get().Clear();
  m_inspectedNode.Reset();
  m_rootNode.Reset();
  for (int index = 0; index < m_treeNodeCount; index++) {
    m_treeNodes[index].Reset();
    m_componentFields[index] = {};
    m_componentNames[index].clear();
    m_componentGroups[index] = {};
    m_componentTypes[index] = nullptr;
    m_componentSources[index] = OwnDocument;
    m_componentKeys[index] = {};
  }
  m_treeNodeCount = 0;
}

void zorynth::EntityAssetEditor::RebuildTree() {
  ClearTree();
  BuildTree();
}

int zorynth::EntityAssetEditor::FindComponentNodeIndex(
    std::string_view type) const {
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_componentNames[index] == type) {
      return index;
    }
  }
  return -1;
}

void zorynth::EntityAssetEditor::InspectSelection() {
  if (m_inspectedNode.IsValid() && m_inspectedNode == m_rootNode) {
    InspectRoot();
    return;
  }
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] == m_inspectedNode) {
      InspectComponent(index);
      return;
    }
  }
  m_inspector.Get().Clear();
}

void zorynth::EntityAssetEditor::InspectComponent(int index) {
  const ComponentType *type = m_componentTypes[index];
  if (type == nullptr) {
    m_inspector.Get().Clear();
    ShowStatus("Type de component inconnu : rien à inspecter");
    return;
  }
  if (!m_componentFields[index].IsMapping()) {
    m_inspector.Get().Clear();
    ShowStatus(m_componentFields[index].FormatError(
        "les champs du component ne sont pas un mapping"));
    return;
  }
  FieldNameCollector fields(*m_assets);
  m_describer->Describe(*type, fields);
  if (IsInherited(index) ||
      IsInParents(m_componentKeys[index], m_componentNames[index])) {
    InspectOverride(index, fields);
    return;
  }
  m_inspector.Get().Inspect(m_document, m_componentFields[index], fields);
}

void zorynth::EntityAssetEditor::InspectRoot() {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    m_inspector.Get().Clear();
    return;
  }
  FieldNameCollector fields(*m_assets);
  std::string parentPath;
  fields.Field(YamlHierarchy::ParentKey, parentPath);
  m_inspector.Get().Inspect(m_document, root, fields);
}

void zorynth::EntityAssetEditor::RebuildTreeSelectingRoot() {
  RebuildTree();
  if (m_rootNode.IsValid()) {
    m_tree.Get().Select(m_rootNode);
  }
}

int zorynth::EntityAssetEditor::CollectInheritedFields(
    std::string_view key, std::string_view type,
    YamlNode (&fields)[YamlHierarchy::MaxDepth]) const {
  int count = 0;
  for (int index = 0; index < m_parentCount; index++) {
    const YamlNode root = m_parents[index].GetRoot();
    const YamlNode components =
        root.IsValid() && root.IsMapping() ? root.Find(key) : YamlNode{};
    const YamlNode component = components.IsValid() && components.IsMapping()
                                   ? components.Find(type)
                                   : YamlNode{};
    if (component.IsValid() && component.IsMapping()) {
      fields[count] = component;
      count++;
    }
  }
  return count;
}

void zorynth::EntityAssetEditor::InspectOverride(
    int index, const FieldNameCollector &fields) {
  const std::string_view key = m_componentKeys[index];
  const YamlNode ownGroup = m_document.GetRoot().Find(key);
  if (!ownGroup.IsValid() || !ownGroup.IsMapping()) {
    m_inspector.Get().Clear();
    ShowStatus("Ajoutez un component à l'entity pour surcharger l'héritage");
    return;
  }
  YamlNode inherited[YamlHierarchy::MaxDepth]{};
  const int count =
      CollectInheritedFields(key, m_componentNames[index], inherited);
  m_inspector.Get().InspectOverride(
      m_document, ownGroup, m_componentNames[index], fields, inherited, count);
  if (IsInherited(index)) {
    ShowStatus("Hérité de '" + std::string(GetSourceDocument(index).GetPath()) +
               "' : modifier un champ le surcharge");
  }
}

void zorynth::EntityAssetEditor::RebuildTreeSelecting(const std::string &type) {
  RebuildTree();
  const int index = FindComponentNodeIndex(type);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
}

void zorynth::EntityAssetEditor::RefreshModified() {
  if (!m_inspector.Get().ConsumeChange()) {
    return;
  }
  m_isModified = true;
  const int selected = FindSelectedNodeIndex();
  ShowStatus("Modifié, non sauvegardé");
  if (m_tree.Get().GetSelected() == m_rootNode) {
    RebuildTreeSelectingRoot();
  } else if (selected >= 0 && IsInherited(selected)) {
    RebuildTreeSelecting(m_componentNames[selected]);
  }
}

void zorynth::EntityAssetEditor::RequestOpen(std::string_view path) {
  RefreshModified();
  if (m_isModified && m_discardConfirmationPath != path) {
    m_discardConfirmationPath = path;
    ShowStatus("Modifications non sauvegardées : cliquez à nouveau pour les "
               "abandonner");
    return;
  }
  Open(path);
}

void zorynth::EntityAssetEditor::Reopen() {
  const int selectedIndex = FindSelectedNodeIndex();
  const std::string path = m_openedPath;
  if (!Open(path) || selectedIndex < 0 || selectedIndex >= m_treeNodeCount) {
    return;
  }
  m_tree.Get().Select(m_treeNodes[selectedIndex]);
}

int zorynth::EntityAssetEditor::FindSelectedNodeIndex() const {
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] == selected) {
      return index;
    }
  }
  return -1;
}

bool zorynth::EntityAssetEditor::AddComponent(std::string_view type) {
  if (!IsOpen()) {
    ShowStatus("Ouvrez une entity avant d'ajouter un component");
    return false;
  }
  if (ComponentRegistry::Find(type) == nullptr) {
    ShowStatus("Component inconnu : '" + std::string(type) + "'");
    return false;
  }
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de l'entity n'est pas un mapping");
    return false;
  }
  if (HasComponent(root, EntityAsset::ComponentsKey, type) ||
      HasComponent(root, ComponentLayers::DebugComponentsKey, type)) {
    ShowStatus("L'entity a déjà un " + std::string(type));
    return false;
  }
  YamlNode components = root.Find(EntityAsset::ComponentsKey);
  if (!components.IsValid()) {
    components = m_document.AddMapping(root, EntityAsset::ComponentsKey);
  } else if (!components.IsMapping()) {
    ShowStatus(components.FormatError("'components' n'est pas un mapping"));
    return false;
  }
  m_document.AddMapping(components, type);
  m_isModified = true;
  RebuildTree();
  const int index = FindComponentNodeIndex(type);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
  ShowStatus("Ajouté, non sauvegardé : " + std::string(type));
  return true;
}

bool zorynth::EntityAssetEditor::CopySelectedComponent() {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !m_componentGroups[index].IsValid()) {
    ShowStatus("Sélectionnez le component à copier dans l'arbre");
    return false;
  }
  CopyToClipboard(
      GetSourceDocument(index).FormatInline(m_componentFields[index]));
  ShowStatus("Valeurs copiées : " + m_componentNames[index]);
  return true;
}

bool zorynth::EntityAssetEditor::PasteComponentValues() {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !m_componentGroups[index].IsValid()) {
    ShowStatus("Sélectionnez le component qui reçoit les valeurs");
    return false;
  }
  if (IsInherited(index)) {
    ShowStatus("Component hérité : ajoutez-le avant d'y coller des valeurs");
    return false;
  }
  const std::string name = m_componentNames[index];
  const std::string previous =
      m_document.FormatInline(m_componentFields[index]);
  const YamlNode group = m_componentGroups[index];
  if (!m_document.SetValueFromText(group, name, ReadClipboard()) ||
      !group.Find(name).IsMapping()) {
    m_document.SetValueFromText(group, name, previous);
    RebuildTree();
    ShowStatus("Le presse-papiers ne contient pas des valeurs de component");
    return false;
  }
  m_isModified = true;
  RebuildTree();
  ShowStatus("Valeurs collées, non sauvegardées : " + name);
  return true;
}

void zorynth::EntityAssetEditor::OnContextAction(int action) {
  if (action == CopyAction) {
    CopySelectedComponent();
  } else if (action == PasteAction) {
    PasteComponentValues();
  } else if (action == RemoveAction) {
    RemoveSelectedComponent();
  }
}

bool zorynth::EntityAssetEditor::OnContextClick(UIElement &target,
                                                sf::Vector2f point) {
  const Handle<UITreeNode> node = m_tree.Get().FindNodeOf(target);
  const Handle<UIContextMenu> menu = UIContextMenu::FindFrom(*this);
  if (!node.IsValid() || !menu.IsValid()) {
    return false;
  }
  m_tree.Get().Select(node);
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !m_componentGroups[index].IsValid()) {
    return false;
  }
  menu.Get().Open(point, HandleOf<ZObject>(*this));
  menu.Get().AddAction("Copier les valeurs");
  menu.Get().AddAction("Coller les valeurs");
  menu.Get().AddAction("Supprimer");
  return true;
}

bool zorynth::EntityAssetEditor::RemoveSelectedComponent() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez le component à supprimer dans l'arbre");
    return false;
  }
  if (IsInherited(index)) {
    ShowStatus("Component hérité : il se supprime dans son parent");
    return false;
  }
  const std::string name = m_componentNames[index];
  m_document.RemoveKey(m_componentGroups[index], name);
  const YamlNode root = m_document.GetRoot();
  RemoveGroupIfEmpty(m_document, root, EntityAsset::ComponentsKey);
  RemoveGroupIfEmpty(m_document, root, ComponentLayers::DebugComponentsKey);
  m_isModified = true;
  RebuildTree();
  ShowStatus("Supprimé, non sauvegardé : " + name);
  return true;
}
