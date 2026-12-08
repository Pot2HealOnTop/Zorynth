#include "editor/SceneAssetEditor.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/ComponentLayers.h"
#include "assets/EntityAsset.h"
#include "assets/SceneAsset.h"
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
#include "yaml/YamlHierarchy.h"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>

namespace {
constexpr std::string_view DefaultPastedId = "entity";
constexpr int MaxCopyNumber = 1000;
REGISTER_UI_ELEMENT(SceneAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucune scène ouverte";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view SceneExtension = ".scene.yaml";
constexpr std::string_view EntityAssetFolder = "assets/entities/";
constexpr std::string_view EntityAssetExtension = ".entity.yaml";
constexpr std::string_view EditorFolder = "assets/editor/";
constexpr std::string_view DefaultComponent = "Transform";
constexpr std::string_view PositionField = "position";
constexpr std::string_view RotationField = "rotation";
constexpr std::string_view PreviewPath = "obj/scene_preview.scene.yaml";
constexpr sf::Time PreviewDelay = sf::milliseconds(500);
constexpr std::string_view ScaleField = "scale";
constexpr int MaxScaleTextLength = 64;
constexpr std::string_view FolderValue = "true";
constexpr std::string_view FolderLabelSuffix = "/";
constexpr std::string_view DebugLabelSuffix = " (debug)";
constexpr std::string_view AssetLabelSuffix = " (asset)";
constexpr std::string_view BackupExtension = ".backup";

std::string FormatEntityAssetContent(const zorynth::YamlDocument &document,
                                     zorynth::YamlNode description) {
  constexpr int CopiedKeyCount = 2;
  constexpr std::string_view CopiedKeys[CopiedKeyCount] = {
      zorynth::SceneAsset::ComponentsKey,
      zorynth::ComponentLayers::DebugComponentsKey};
  std::string content;
  const zorynth::YamlNode base =
      description.Find(zorynth::SceneAsset::EntityKey);
  if (base.IsValid()) {
    content += std::string(zorynth::YamlHierarchy::ParentKey) + ": " +
               document.FormatInline(base) + "\n";
  }
  for (int index = 0; index < CopiedKeyCount; index++) {
    const zorynth::YamlNode value = description.Find(CopiedKeys[index]);
    if (value.IsValid()) {
      content += std::string(CopiedKeys[index]) + ": " +
                 document.FormatInline(value) + "\n";
    }
  }
  return content;
}

bool IsEmptyMapping(zorynth::YamlNode node) {
  return node.IsValid() && node.IsMapping() && node.GetCount() == 0;
}

bool HasInLevels(const zorynth::EntityAsset &asset, std::string_view groupKey,
                 std::string_view name) {
  for (int level = 0; level < asset.GetLevelCount(); level++) {
    const zorynth::YamlNode components =
        groupKey == zorynth::SceneAsset::ComponentsKey
            ? asset.GetComponents(level)
            : asset.GetDebugComponents(level);
    if (components.IsValid() && components.IsMapping() &&
        components.Find(name).IsValid()) {
      return true;
    }
  }
  return false;
}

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

int CountEntityId(zorynth::YamlNode entities, std::string_view id) {
  if (!entities.IsValid() || !entities.IsMapping()) {
    return 0;
  }
  int count = 0;
  for (int index = 0; index < entities.GetCount(); index++) {
    if (entities.GetKey(index).GetScalar() == id) {
      count++;
    }
    const zorynth::YamlNode description = entities.GetValue(index);
    if (description.IsMapping()) {
      count +=
          CountEntityId(description.Find(zorynth::SceneAsset::ChildrenKey), id);
    }
  }
  return count;
}
} // namespace

zorynth::SceneAssetEditor::SceneAssetEditor() = default;

zorynth::SceneAssetEditor::~SceneAssetEditor() = default;

bool zorynth::SceneAssetEditor::Open(std::string_view path) {
  ClearTree();
  const bool isOtherScene = path != m_openedPath;
  if (isOtherScene) {
    m_tree.Get().ForgetCollapsed();
  }
  if (!m_document.TryLoad(path)) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus(m_document.GetError());
    m_preview.Get().ShowScene({});
    return false;
  }
  m_openedPath = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  m_hasPendingPreview = false;
  m_discardConfirmationPath.clear();
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  BuildTree();
  ShowPreview(m_openedPath);
  if (isOtherScene) {
    m_history.Reset(m_document.Format());
  }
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
  MarkModified();
  ShowStatus("Supprimée avec ses enfants, non sauvegardée : " + id);
  return true;
}

bool zorynth::SceneAssetEditor::AddComponentToSelected(std::string_view type) {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || m_isFolder[index]) {
    ShowStatus("Sélectionnez l'entity qui reçoit le component");
    return false;
  }
  if (ComponentRegistry::Find(type) == nullptr) {
    ShowStatus("Component inconnu : '" + std::string(type) + "'");
    return false;
  }
  if (FindComponentNodeIndex(type, SceneAsset::ComponentsKey) >= 0 ||
      FindComponentNodeIndex(type, ComponentLayers::DebugComponentsKey) >= 0) {
    ShowStatus("L'entity a déjà un " + std::string(type));
    return false;
  }
  const YamlNode description = m_entityDescriptions[index];
  YamlNode components = description.Find(SceneAsset::ComponentsKey);
  if (!components.IsValid()) {
    components = m_document.AddMapping(description, SceneAsset::ComponentsKey);
  } else if (!components.IsMapping()) {
    ShowStatus(components.FormatError("'components' n'est pas un mapping"));
    return false;
  }
  m_document.AddMapping(components, type);
  MarkModified();
  RelistComponents(type);
  ShowStatus("Ajouté, non sauvegardé : " + std::string(type));
  return true;
}

bool zorynth::SceneAssetEditor::ConvertSelectedToAsset(std::string_view name) {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || m_isFolder[index]) {
    ShowStatus("Sélectionnez l'entity à convertir (pas un dossier)");
    return false;
  }
  if (!IsValidAssetName(name)) {
    ShowStatus("Nom invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  const std::string path = std::string(EntityAssetFolder) + std::string(name) +
                           std::string(EntityAssetExtension);
  std::error_code existsError;
  if (std::filesystem::exists(path, existsError) ||
      !m_assets->FindByPath<EntityAsset>(path).GetKey().IsNull()) {
    ShowStatus("'" + path + "' existe déjà");
    return false;
  }
  const YamlNode description = m_entityDescriptions[index];
  if (!WriteFile(path, FormatEntityAssetContent(m_document, description))) {
    ShowStatus("Création impossible : '" + path + "' non inscriptible");
    return false;
  }
  std::string error;
  if (!ValidateAssets(error)) {
    std::filesystem::remove(path, existsError);
    ShowStatus("Conversion annulée, entity asset invalide : " + error);
    return false;
  }
  m_assets->RegisterFile<EntityAsset>(path);
  m_document.RemoveKey(description, SceneAsset::ComponentsKey);
  m_document.RemoveKey(description, ComponentLayers::DebugComponentsKey);
  m_document.SetScalarValue(description, SceneAsset::EntityKey, path);
  MarkModified();
  RelistComponents({});
  ShowStatus("Converti en " + path + ", scène non sauvegardée");
  return true;
}

bool zorynth::SceneAssetEditor::RemoveSelectedComponent() {
  const int index = FindSelectedComponentIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez le component à retirer");
    return false;
  }
  const std::string name = m_componentNames[index];
  const std::string_view groupKey = m_componentGroupKeys[index];
  const YamlNode group = m_listedDescription.Find(groupKey);
  if (!group.IsValid() || !group.IsMapping() || !group.Find(name).IsValid()) {
    ShowStatus("'" + name + "' vient de l'entity asset : rien à retirer");
    return false;
  }
  m_document.RemoveKey(group, name);
  if (IsEmptyMapping(group)) {
    m_document.RemoveKey(m_listedDescription, groupKey);
  }
  MarkModified();
  RelistComponents({});
  ShowStatus("Retiré de la scène, non sauvegardé : " + name +
             " (s'il vient de l'entity asset, ses valeurs d'origine restent)");
  return true;
}

void zorynth::SceneAssetEditor::RelistComponents(
    std::string_view componentToSelect) {
  ClearComponents();
  m_listedEntityNode.Reset();
  m_pendingComponentSelection = componentToSelect;
}

int zorynth::SceneAssetEditor::FindSelectedComponentIndex() const {
  const Handle<UITreeNode> selected = m_componentTree.Get().GetSelected();
  for (int index = 0; index < m_componentNodeCount; index++) {
    if (m_componentNodes[index] == selected) {
      return index;
    }
  }
  return -1;
}

bool zorynth::SceneAssetEditor::CopySelectedEntity() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'entity à copier");
    return false;
  }
  m_copiedId = m_entityIds[index];
  m_copiedText = m_document.FormatInline(m_entityDescriptions[index]);
  CopyToClipboard(m_copiedText);
  ShowStatus("Copiée : " + m_copiedId);
  return true;
}

bool zorynth::SceneAssetEditor::CutSelectedEntity() {
  if (!CopySelectedEntity()) {
    return false;
  }
  const int index = FindSelectedNodeIndex();
  m_document.RemoveKey(m_entityGroups[index], m_copiedId);
  RebuildTree();
  MarkModified();
  ShowStatus("Coupée, non sauvegardée : " + m_copiedId);
  return true;
}

bool zorynth::SceneAssetEditor::PasteEntity() {
  if (!IsOpen()) {
    ShowStatus("Ouvrez une scène avant d'y coller une entity");
    return false;
  }
  const YamlNode group = FindTargetGroup();
  if (!group.IsValid()) {
    return false;
  }
  const std::string text = ReadClipboard();
  return InsertEntity(group, FindPastedBaseId(text), text);
}

bool zorynth::SceneAssetEditor::PasteEntityAsChild() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'entity parente");
    return false;
  }
  const YamlNode group =
      FindOrAddChildGroup(m_entityDescriptions[index], SceneAsset::ChildrenKey);
  if (!group.IsValid()) {
    return false;
  }
  const std::string text = ReadClipboard();
  return InsertEntity(group, FindPastedBaseId(text), text);
}

bool zorynth::SceneAssetEditor::PasteEntityIntoSelection() {
  return FindSelectedNodeIndex() >= 0 ? PasteEntityAsChild() : PasteEntity();
}

std::string
zorynth::SceneAssetEditor::FindPastedBaseId(const std::string &text) const {
  return text == m_copiedText && !m_copiedId.empty()
             ? m_copiedId
             : std::string(DefaultPastedId);
}

bool zorynth::SceneAssetEditor::DuplicateSelectedEntity() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'entity à dupliquer");
    return false;
  }
  const std::string id = m_entityIds[index];
  return InsertEntity(m_entityGroups[index], id,
                      m_document.FormatInline(m_entityDescriptions[index]));
}

bool zorynth::SceneAssetEditor::RenameSelectedEntity(std::string_view id) {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'entity à renommer");
    return false;
  }
  if (!CheckNewId(id)) {
    return false;
  }
  const std::string oldId = m_entityIds[index];
  m_document.RenameKey(m_entityGroups[index], oldId, id);
  SelectAdded(id, "Renommée " + oldId + ", non sauvegardée : ");
  return true;
}

void zorynth::SceneAssetEditor::OnContextAction(int action) {
  if (action < 0 || action >= m_contextActionCount) {
    return;
  }
  switch (m_contextActions[action]) {
  case ContextAction::Copy:
    CopySelectedEntity();
    break;
  case ContextAction::Cut:
    CutSelectedEntity();
    break;
  case ContextAction::Paste:
    PasteEntity();
    break;
  case ContextAction::PasteAsChild:
    PasteEntityAsChild();
    break;
  case ContextAction::Duplicate:
    DuplicateSelectedEntity();
    break;
  case ContextAction::Rename:
    RenameSelectedEntity(m_entityId.Get().GetTypedString());
    break;
  case ContextAction::Remove:
    RemoveSelectedEntity();
    break;
  case ContextAction::ConvertToAsset:
    ConvertSelectedToAsset(m_entityId.Get().GetTypedString());
    break;
  case ContextAction::RemoveComponent:
    RemoveSelectedComponent();
    break;
  }
}

bool zorynth::SceneAssetEditor::OnContextClick(UIElement &target,
                                               sf::Vector2f point) {
  const Handle<UIContextMenu> menu = UIContextMenu::FindFrom(*this);
  if (!menu.IsValid()) {
    return false;
  }
  m_contextActionCount = 0;
  const Handle<UITreeNode> componentNode =
      m_componentTree.Get().FindNodeOf(target);
  if (componentNode.IsValid()) {
    m_componentTree.Get().Select(componentNode);
    menu.Get().Open(point, HandleOf<ZObject>(*this));
    AddContextAction(menu.Get(), "Retirer de l'entity",
                     ContextAction::RemoveComponent);
    return true;
  }
  const Handle<UITreeNode> node = &target == &m_preview.Get()
                                      ? FindPreviewNodeAt(point)
                                      : m_tree.Get().FindNodeOf(target);
  if (!node.IsValid()) {
    return false;
  }
  m_tree.Get().Select(node);
  menu.Get().Open(point, HandleOf<ZObject>(*this));
  AddContextAction(menu.Get(), "Copier", ContextAction::Copy);
  AddContextAction(menu.Get(), "Couper", ContextAction::Cut);
  AddContextAction(menu.Get(), "Coller", ContextAction::Paste);
  AddContextAction(menu.Get(), "Coller comme enfant",
                   ContextAction::PasteAsChild);
  AddContextAction(menu.Get(), "Dupliquer", ContextAction::Duplicate);
  AddContextAction(menu.Get(), "Renommer avec l'id saisi",
                   ContextAction::Rename);
  AddContextAction(menu.Get(),
                   "Convertir en entity asset (nommé par l'id saisi)",
                   ContextAction::ConvertToAsset);
  AddContextAction(menu.Get(), "Supprimer", ContextAction::Remove);
  return true;
}

zorynth::Handle<zorynth::UITreeNode>
zorynth::SceneAssetEditor::FindPreviewNodeAt(sf::Vector2f point) const {
  const int index = FindEntityNodeIndex(m_preview.Get().FindEntityIdAt(point));
  return index >= 0 ? m_treeNodes[index] : Handle<UITreeNode>{};
}

void zorynth::SceneAssetEditor::AddContextAction(UIContextMenu &menu,
                                                 std::string_view label,
                                                 ContextAction action) {
  m_contextActions[m_contextActionCount] = action;
  m_contextActionCount++;
  menu.AddAction(label);
}

bool zorynth::SceneAssetEditor::InsertEntity(YamlNode group,
                                             std::string_view baseId,
                                             const std::string &text) {
  const YamlNode entities = m_document.GetRoot().Find(SceneAsset::EntitiesKey);
  const std::string id = HasEntityId(entities, baseId)
                             ? FindFreeEntityId(baseId)
                             : std::string(baseId);
  if (!m_document.SetValueFromText(group, id, text)) {
    ShowStatus("Le presse-papiers ne contient pas une entity");
    return false;
  }
  const YamlNode entity = group.Find(id);
  if (!entity.IsMapping()) {
    m_document.RemoveKey(group, id);
    ShowStatus("Le presse-papiers ne contient pas une entity");
    return false;
  }
  RenameDuplicatedChildIds(entity);
  SelectAdded(id, "Collée, non sauvegardée : ");
  return true;
}

void zorynth::SceneAssetEditor::RenameDuplicatedChildIds(YamlNode entity) {
  const YamlNode children = entity.Find(SceneAsset::ChildrenKey);
  if (!children.IsValid() || !children.IsMapping()) {
    return;
  }
  const YamlNode entities = m_document.GetRoot().Find(SceneAsset::EntitiesKey);
  for (int index = 0; index < children.GetCount(); index++) {
    const std::string id(children.GetKey(index).GetScalar());
    if (CountEntityId(entities, id) > 1) {
      m_document.RenameKey(children, id, FindFreeEntityId(id));
    }
    const YamlNode child = children.GetValue(index);
    if (child.IsMapping()) {
      RenameDuplicatedChildIds(child);
    }
  }
}

std::string
zorynth::SceneAssetEditor::FindFreeEntityId(std::string_view base) const {
  const YamlNode entities = m_document.GetRoot().Find(SceneAsset::EntitiesKey);
  for (int number = 1; number < MaxCopyNumber; number++) {
    const std::string id = FormatCopyKey(base, number);
    if (!HasEntityId(entities, id)) {
      return id;
    }
  }
  Fatal("SceneAssetEditor::FindFreeEntityId: no free id");
}

bool zorynth::SceneAssetEditor::Save() {
  RefreshModified();
  if (!IsOpen()) {
    ShowStatus("Aucune scène ouverte à sauvegarder");
    return false;
  }
  std::string original;
  if (!ReadFile(m_openedPath, original)) {
    ShowStatus("Sauvegarde impossible : '" + m_openedPath + "' illisible");
    return false;
  }
  const YamlNode root = m_document.GetRoot();
  if (root.IsValid() && root.IsMapping()) {
    RemoveEmptyOverrides(root.Find(SceneAsset::EntitiesKey));
  }
  if (!m_document.TrySave(m_openedPath)) {
    ShowStatus(m_document.GetError());
    return false;
  }
  std::string error;
  if (!ValidateAssets(error)) {
    WriteFile(m_openedPath, original);
    ShowStatus("Sauvegarde annulée, scène invalide : " + error);
    return false;
  }
  Reopen();
  ShowStatus("Sauvegardée");
  return true;
}

void zorynth::SceneAssetEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_saveButton.Get()) {
    Save();
    return;
  }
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
    RequestOpen(path);
  }
}

void zorynth::SceneAssetEditor::OnFatal() {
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

void zorynth::SceneAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_componentTree = FindPart<UITreeView>("components");
  m_inspector = FindPart<UIInspector>("inspector");
  m_preview = FindPart<UIWorldView>("preview");
  m_describer = std::make_unique<EditorComponentDescriber>(context.Assets);
  m_entityId = FindPart<UITextField>("entity_id");
  m_entityAsset = FindPart<UITextField>("entity_asset");
  m_componentType = FindPart<UITextField>("component_type");
  m_addEntityButton = FindPart<UIButton>("add_entity");
  m_addEntityButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_addFolderButton = FindPart<UIButton>("add_folder");
  m_addFolderButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_removeEntityButton = FindPart<UIButton>("remove_entity");
  m_removeEntityButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_saveButton = FindPart<UIButton>("save");
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
  m_title.Get().SetString(NoAssetTitle);
  SetupSplitLayout();
  ListAssets(context.Assets);
}

void zorynth::SceneAssetEditor::SetupSplitLayout() {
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
  m_splitLayout.AddPart(m_componentTree, EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(m_componentType, EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(FindPart<UIElement>("entity_tools"),
                        EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(m_assetList, EditorSplitLayout::Role::List);
  m_splitLayout.AddPart(m_tree, EditorSplitLayout::Role::BelowList);
}

void zorynth::SceneAssetEditor::HandleShortcuts(const action::UI &actions) {
  if (actions.Save.IsPressedThisFrame()) {
    Save();
  }
  if (HasDescendantCapturingKeyboard()) {
    return;
  }
  if (actions.Copy.IsPressedThisFrame()) {
    CopySelectedEntity();
  }
  if (actions.Cut.IsPressedThisFrame()) {
    CutSelectedEntity();
  }
  if (actions.Paste.IsPressedThisFrame()) {
    PasteEntityIntoSelection();
  }
  if (actions.Undo.IsPressedThisFrame()) {
    UndoChange();
  }
  if (actions.Redo.IsPressedThisFrame()) {
    RedoChange();
  }
}

void zorynth::SceneAssetEditor::RecordHistory(const action::UI &actions) {
  const bool isEditing =
      actions.Click.GetValue() || HasDescendantCapturingKeyboard();
  if (IsOpen() && IsVisibleInHierarchy() && !isEditing) {
    m_history.Record(m_document.Format());
  }
}

bool zorynth::SceneAssetEditor::UndoChange() {
  std::string text;
  if (!m_history.Undo(text)) {
    ShowStatus("Rien à annuler");
    return false;
  }
  RestoreText(text);
  ShowStatus("Annulé, non sauvegardé");
  return true;
}

bool zorynth::SceneAssetEditor::RedoChange() {
  std::string text;
  if (!m_history.Redo(text)) {
    ShowStatus("Rien à rétablir");
    return false;
  }
  RestoreText(text);
  ShowStatus("Rétabli, non sauvegardé");
  return true;
}

void zorynth::SceneAssetEditor::RestoreText(const std::string &text) {
  const int selected = FindSelectedNodeIndex();
  const std::string selectedId = selected >= 0 ? m_entityIds[selected] : "";
  ClearTree();
  if (!m_document.TryLoadText(text)) {
    ShowStatus(m_document.GetError());
    return;
  }
  BuildTree();
  const int index = FindEntityNodeIndex(selectedId);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
  MarkModified();
}

void zorynth::SceneAssetEditor::OnUpdate(const GameContext &context) {
  const action::UI &actions = context.Input.GetUIActionMap();
  if (IsVisibleInHierarchy()) {
    HandleShortcuts(actions);
  }
  m_splitLayout.Apply(GetRect().size.x,
                      EditorSplitLayout::DefaultMinCenterWidth);
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
  RefreshModified();
  SelectPickedEntity();
  ApplyMovedEntity();
  ApplyRotatedEntity();
  ApplyScaledEntity();
  RefreshPendingPreview();
  const Handle<UITreeNode> selectedEntity = m_tree.Get().GetSelected();
  if (selectedEntity != m_listedEntityNode) {
    m_listedEntityNode = selectedEntity;
    ListComponents();
  }
  const Handle<UITreeNode> selectedComponent =
      m_componentTree.Get().GetSelected();
  if (selectedComponent != m_inspectedComponentNode) {
    m_inspectedComponentNode = selectedComponent;
    for (int index = 0; index < m_componentNodeCount; index++) {
      if (m_componentNodes[index] == selectedComponent) {
        InspectComponent(index);
      }
    }
  }
  SuggestEntityAssets();
  SuggestComponentTypes();
  RecordHistory(actions);
}

void zorynth::SceneAssetEditor::SuggestEntityAssets() {
  const Handle<UISuggestionList> suggestions =
      UISuggestionList::OpenWhileEditing(*this, m_entityAsset);
  if (!suggestions.IsValid()) {
    return;
  }
  for (std::size_t index = 0; index < catalog::Entities.size(); index++) {
    suggestions.Get().AddSuggestion(catalog::Entities[index]->GetPath());
  }
}

void zorynth::SceneAssetEditor::SuggestComponentTypes() {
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
    AddComponentToSelected(m_componentType.Get().GetString());
  }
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
  if (path.starts_with(EditorFolder)) {
    return true;
  }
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
  ClearComponents();
  m_listedEntityNode.Reset();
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
  return FindOrAddChildGroup(owner, key);
}

zorynth::YamlNode
zorynth::SceneAssetEditor::FindOrAddChildGroup(YamlNode owner,
                                               std::string_view key) {
  if (!owner.IsMapping()) {
    ShowStatus(owner.FormatError("pas un mapping, rien ne peut y être ajouté"));
    return {};
  }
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
  MarkModified();
  RebuildTree();
  const int index = FindEntityNodeIndex(id);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
  ShowStatus(std::string(message) + std::string(id));
}

void zorynth::SceneAssetEditor::ListComponents() {
  ClearComponents();
  m_preview.Get().SetSelectedEntity("");
  const int index = FindSelectedNodeIndex();
  if (index < 0 || m_isFolder[index]) {
    return;
  }
  m_preview.Get().SetSelectedEntity(m_entityIds[index]);
  const YamlNode description = m_entityDescriptions[index];
  if (!description.IsMapping()) {
    ShowStatus(description.FormatError("l'entity n'est pas un mapping"));
    return;
  }
  m_listedDescription = description;
  AddComponentNodes(description.Find(SceneAsset::ComponentsKey),
                    SceneAsset::ComponentsKey, "");
  AddComponentNodes(description.Find(ComponentLayers::DebugComponentsKey),
                    ComponentLayers::DebugComponentsKey, DebugLabelSuffix);
  AddAssetComponentNodes(description);
  SelectPendingComponent();
}

void zorynth::SceneAssetEditor::SelectPendingComponent() {
  if (m_pendingComponentSelection.empty()) {
    return;
  }
  const int index = FindComponentNodeIndex(m_pendingComponentSelection,
                                           SceneAsset::ComponentsKey);
  m_pendingComponentSelection.clear();
  if (index >= 0) {
    m_componentTree.Get().Select(m_componentNodes[index]);
  }
}

void zorynth::SceneAssetEditor::ClearComponents() {
  m_componentTree.Get().Clear();
  m_inspector.Get().Clear();
  m_inspectedComponentNode.Reset();
  m_listedDescription = {};
  for (int index = 0; index < m_componentNodeCount; index++) {
    m_componentNodes[index].Reset();
    m_componentNames[index].clear();
    m_componentGroupKeys[index] = {};
  }
  m_componentNodeCount = 0;
}

void zorynth::SceneAssetEditor::AddComponentNodes(
    YamlNode components, std::string_view groupKey,
    std::string_view labelSuffix) {
  if (!components.IsValid() || !components.IsMapping()) {
    return;
  }
  for (int index = 0; index < components.GetCount(); index++) {
    const std::string_view name = components.GetKey(index).GetScalar();
    if (FindComponentNodeIndex(name, groupKey) >= 0) {
      continue;
    }
    if (m_componentNodeCount >= MaxComponentNodes ||
        m_componentTree.Get().GetChildCount() >= MaxChildren) {
      ShowStatus("Liste tronquée : trop de components à afficher");
      return;
    }
    m_componentNodes[m_componentNodeCount] = m_componentTree.Get().AddNode(
        std::string(name) + std::string(labelSuffix));
    m_componentNames[m_componentNodeCount] = name;
    m_componentGroupKeys[m_componentNodeCount] = groupKey;
    m_componentNodeCount++;
  }
}

void zorynth::SceneAssetEditor::AddAssetComponentNodes(YamlNode description) {
  const YamlNode path = description.Find(SceneAsset::EntityKey);
  if (!path.IsValid() || !path.IsScalar()) {
    return;
  }
  const SoftAsset<EntityAsset> reference =
      m_assets->FindByPath<EntityAsset>(path.GetScalar());
  if (reference.IsNull()) {
    ShowStatus(path.FormatError("entity asset inconnu"));
    return;
  }
  const AssetHandle<EntityAsset> asset = m_assets->Load(reference.GetKey());
  for (int level = 0; level < asset->GetLevelCount(); level++) {
    AddComponentNodes(asset->GetComponents(level), SceneAsset::ComponentsKey,
                      AssetLabelSuffix);
    AddComponentNodes(
        asset->GetDebugComponents(level), ComponentLayers::DebugComponentsKey,
        std::string(DebugLabelSuffix) + std::string(AssetLabelSuffix));
  }
}

int zorynth::SceneAssetEditor::FindComponentNodeIndex(
    std::string_view name, std::string_view groupKey) const {
  for (int index = 0; index < m_componentNodeCount; index++) {
    if (m_componentNames[index] == name &&
        m_componentGroupKeys[index] == groupKey) {
      return index;
    }
  }
  return -1;
}

void zorynth::SceneAssetEditor::InspectComponent(int index) {
  m_inspector.Get().Clear();
  const ComponentType *type = ComponentRegistry::Find(m_componentNames[index]);
  if (type == nullptr) {
    ShowStatus("Type de component inconnu : rien à inspecter");
    return;
  }
  const std::string_view groupKey = m_componentGroupKeys[index];
  YamlNode group = m_listedDescription.Find(groupKey);
  if (!group.IsValid()) {
    group = m_document.AddMapping(m_listedDescription, groupKey);
  } else if (!group.IsMapping()) {
    ShowStatus(group.FormatError("'" + std::string(groupKey) +
                                 "' n'est pas un mapping"));
    return;
  }
  YamlNode fields = group.Find(m_componentNames[index]);
  if (!fields.IsValid()) {
    fields = m_document.AddMapping(group, m_componentNames[index]);
  } else if (!fields.IsMapping()) {
    ShowStatus(
        fields.FormatError("les champs du component ne sont pas un mapping"));
    return;
  }
  FieldNameCollector collector(*m_assets);
  m_describer->Describe(*type, collector);
  m_inspector.Get().Inspect(m_document, fields, collector);
  m_inspector.Get().SetReferenceChoices(m_entityIds, m_treeNodeCount);
}

void zorynth::SceneAssetEditor::Reopen() {
  const int selected = FindSelectedNodeIndex();
  const std::string selectedId = selected >= 0 ? m_entityIds[selected] : "";
  const std::string path = m_openedPath;
  if (!Open(path)) {
    return;
  }
  const int index = FindEntityNodeIndex(selectedId);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
}

void zorynth::SceneAssetEditor::RemoveEmptyOverrides(YamlNode entities) {
  if (!entities.IsValid() || !entities.IsMapping()) {
    return;
  }
  for (int index = 0; index < entities.GetCount(); index++) {
    const YamlNode description = entities.GetValue(index);
    if (!description.IsMapping()) {
      continue;
    }
    RemoveEmptyOverrides(description.Find(SceneAsset::ChildrenKey));
    const YamlNode path = description.Find(SceneAsset::EntityKey);
    if (!path.IsValid() || !path.IsScalar()) {
      continue;
    }
    const SoftAsset<EntityAsset> reference =
        m_assets->FindByPath<EntityAsset>(path.GetScalar());
    if (reference.IsNull()) {
      continue;
    }
    const AssetHandle<EntityAsset> asset = m_assets->Load(reference.GetKey());
    RemoveEmptyInheritedComponents(description, SceneAsset::ComponentsKey,
                                   *asset);
    RemoveEmptyInheritedComponents(description,
                                   ComponentLayers::DebugComponentsKey, *asset);
  }
}

void zorynth::SceneAssetEditor::RemoveEmptyInheritedComponents(
    YamlNode description, std::string_view groupKey, const EntityAsset &asset) {
  const YamlNode components = description.Find(groupKey);
  if (!components.IsValid() || !components.IsMapping()) {
    return;
  }
  int index = 0;
  while (index < components.GetCount()) {
    const std::string name(components.GetKey(index).GetScalar());
    if (IsEmptyMapping(components.GetValue(index)) &&
        HasInLevels(asset, groupKey, name)) {
      m_document.RemoveKey(components, name);
    } else {
      index++;
    }
  }
  if (IsEmptyMapping(components)) {
    m_document.RemoveKey(description, groupKey);
  }
}

void zorynth::SceneAssetEditor::MarkModified() {
  m_isModified = true;
  m_hasPendingPreview = true;
  m_pendingPreviewClock.restart();
}

void zorynth::SceneAssetEditor::RefreshPendingPreview() {
  if (!m_hasPendingPreview ||
      m_pendingPreviewClock.getElapsedTime() < PreviewDelay) {
    return;
  }
  m_hasPendingPreview = false;
  const std::string previewPath(PreviewPath);
  if (!m_document.TrySave(previewPath)) {
    ShowStatus("Aperçu non mis à jour : écriture impossible");
    return;
  }
  std::string error;
  if (!ValidateScene(previewPath, error)) {
    ShowStatus("Aperçu non mis à jour : " + error);
    return;
  }
  ShowPreview(previewPath);
}

void zorynth::SceneAssetEditor::RefreshModified() {
  if (m_inspector.Get().ConsumeChange()) {
    MarkModified();
    ShowStatus("Modifiée, non sauvegardée");
  }
}

void zorynth::SceneAssetEditor::RequestOpen(std::string_view path) {
  RefreshModified();
  if (m_isModified && m_discardConfirmationPath != path) {
    m_discardConfirmationPath = path;
    ShowStatus("Modifications non sauvegardées : cliquez à nouveau pour les "
               "abandonner");
    return;
  }
  Open(path);
}

void zorynth::SceneAssetEditor::ShowPreview(const std::string &path) {
  AssetKey<SceneAsset> key = m_assets->FindByPath<SceneAsset>(path).GetKey();
  if (key.IsNull()) {
    key = m_assets->RegisterFile<SceneAsset>(path).GetKey();
  }
  m_preview.Get().ShowScene(m_assets->Reload(key));
}

void zorynth::SceneAssetEditor::SelectPickedEntity() {
  std::string pickedId;
  if (!m_preview.Get().ConsumePickedEntity(pickedId)) {
    return;
  }
  const int index = FindEntityNodeIndex(pickedId);
  if (index >= 0) {
    m_tree.Get().Select(m_treeNodes[index]);
  }
}

zorynth::YamlNode zorynth::SceneAssetEditor::FindOrAddTransformDescription(
    const std::string &id) {
  const int index = FindEntityNodeIndex(id);
  if (index < 0 || !m_entityDescriptions[index].IsMapping()) {
    return {};
  }
  const YamlNode description = m_entityDescriptions[index];
  YamlNode components = description.Find(SceneAsset::ComponentsKey);
  if (!components.IsValid()) {
    components = m_document.AddMapping(description, SceneAsset::ComponentsKey);
  }
  YamlNode transform =
      components.IsMapping() ? components.Find(DefaultComponent) : YamlNode{};
  if (components.IsMapping() && !transform.IsValid()) {
    transform = m_document.AddMapping(components, DefaultComponent);
  }
  if (!transform.IsValid() || !transform.IsMapping()) {
    ShowStatus("Gizmo non enregistré : le Transform de '" + id +
               "' n'est pas un mapping");
    return {};
  }
  return transform;
}

void zorynth::SceneAssetEditor::ApplyMovedEntity() {
  std::string id;
  sf::Vector2f position;
  if (!m_preview.Get().ConsumeMovedEntity(id, position)) {
    return;
  }
  const YamlNode transform = FindOrAddTransformDescription(id);
  if (!transform.IsValid()) {
    return;
  }
  const std::string text = "[" + std::to_string(static_cast<int>(position.x)) +
                           ", " + std::to_string(static_cast<int>(position.y)) +
                           "]";
  m_document.SetValueFromText(transform, PositionField, text);
  MarkModified();
  RefreshInspectedComponent();
  ShowStatus("Déplacée, non sauvegardée : " + id);
}

void zorynth::SceneAssetEditor::ApplyRotatedEntity() {
  std::string id;
  sf::Angle rotation;
  if (!m_preview.Get().ConsumeRotatedEntity(id, rotation)) {
    return;
  }
  const YamlNode transform = FindOrAddTransformDescription(id);
  if (!transform.IsValid()) {
    return;
  }
  const long degrees = std::lround(rotation.wrapSigned().asDegrees());
  m_document.SetValueFromText(transform, RotationField,
                              std::to_string(degrees));
  MarkModified();
  RefreshInspectedComponent();
  ShowStatus("Tournée, non sauvegardée : " + id);
}

void zorynth::SceneAssetEditor::ApplyScaledEntity() {
  std::string id;
  sf::Vector2f scale;
  if (!m_preview.Get().ConsumeScaledEntity(id, scale)) {
    return;
  }
  const YamlNode transform = FindOrAddTransformDescription(id);
  if (!transform.IsValid()) {
    return;
  }
  char text[MaxScaleTextLength]{};
  std::snprintf(text, MaxScaleTextLength, "[%g, %g]",
                static_cast<double>(scale.x), static_cast<double>(scale.y));
  m_document.SetValueFromText(transform, ScaleField, text);
  MarkModified();
  RefreshInspectedComponent();
  ShowStatus("Redimensionnée, non sauvegardée : " + id);
}

void zorynth::SceneAssetEditor::RefreshInspectedComponent() {
  for (int index = 0; index < m_componentNodeCount; index++) {
    if (m_componentNodes[index] == m_inspectedComponentNode) {
      InspectComponent(index);
      return;
    }
  }
}
