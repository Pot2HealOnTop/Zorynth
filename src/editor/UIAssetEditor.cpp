#include "editor/UIAssetEditor.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/SoftAsset.h"
#include "assets/UIAsset.h"
#include "assets/UILayout.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "editor/EditorAssetList.h"
#include "editor/EditorClipboard.h"
#include "editor/EditorFiles.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIContextMenu.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UIScreen.h"
#include "ui/UISourceList.h"
#include "ui/UISplitter.h"
#include "ui/UISuggestionList.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "ui/UITreeNode.h"
#include "ui/UITreeView.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

namespace {
constexpr std::string_view DefaultPastedId = "element";

std::string FormatAssetContent(const zorynth::YamlDocument &document,
                               zorynth::YamlNode element) {
  std::string content;
  for (int index = 0; index < element.GetCount(); index++) {
    content += document.FormatInline(element.GetKey(index)) + ": " +
               document.FormatInline(element.GetValue(index)) + "\n";
  }
  return content;
}
REGISTER_UI_ELEMENT(UIAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucun asset ouvert";
constexpr std::string_view ChildrenKey = "children";
constexpr std::string_view TypeKey = "type";
constexpr std::string_view RootLabel = "racine";
constexpr std::string_view SourcesLabel = "[sources]";
constexpr std::string_view PassLabel = "[pass]";

zorynth::Handle<zorynth::UIElement>
FindDirectChild(zorynth::Handle<zorynth::UIElement> parent,
                std::string_view name) {
  if (!parent.IsValid()) {
    return {};
  }
  for (std::size_t index = 0; index < parent.Get().GetChildCount(); index++) {
    const zorynth::Handle<zorynth::UIElement> child =
        parent.Get().GetChild(index);
    if (child.Get().GetName() == name) {
      return child;
    }
  }
  return {};
}

constexpr std::string_view BackupExtension = ".backup";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view UIExtension = ".ui.yaml";
constexpr std::string_view ScreenFolder = "assets/screens/";
constexpr std::string_view ElementFolder = "assets/ui/";
constexpr std::string_view NewScreenContent = "children: {}\n";
constexpr std::string_view NewElementContent = "type: UIElement\n";

constexpr int NoParentIndex = -1;

std::string ListValueTypeNames() {
  std::string names;
  for (int index = 0; index < zorynth::DataSourceValueType::GetCount();
       index++) {
    if (index > 0) {
      names += ", ";
    }
    names += zorynth::DataSourceValueType::Get(index).GetName();
  }
  return names;
}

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
  const bool isOtherAsset = path != m_openedPath;
  if (isOtherAsset) {
    m_tree.Get().ForgetCollapsed();
  }
  ClearPreview();
  if (!m_document.TryLoad(path)) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus(m_document.GetError());
    return false;
  }
  m_openedPath = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  m_discardConfirmationPath.clear();
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  BuildTree(ShowPreview());
  if (isOtherAsset) {
    m_history.Reset(m_document.Format());
  }
  return true;
}

bool zorynth::UIAssetEditor::Save() {
  RefreshModified();
  if (!IsOpen()) {
    ShowStatus("Aucun asset ouvert à sauvegarder");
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
    ShowStatus("Sauvegarde annulée, asset invalide : " + error);
    return false;
  }
  const SoftAsset<UIAsset> asset = m_assets->FindByPath<UIAsset>(m_openedPath);
  if (!asset.GetKey().IsNull()) {
    m_previewAsset = m_assets->Reload(asset.GetKey());
  }
  Reopen();
  ShowStatus("Sauvegardé");
  return true;
}

zorynth::YamlNode zorynth::UIAssetEditor::GetSelectedMapping() const {
  const int index = FindSelectedNodeIndex();
  return index >= 0 ? m_treeMappings[index] : YamlNode();
}

bool zorynth::UIAssetEditor::CreateScreen(std::string_view name) {
  return CreateAsset(ScreenFolder, name, NewScreenContent);
}

bool zorynth::UIAssetEditor::CreateElement(std::string_view name) {
  return CreateAsset(ElementFolder, name, NewElementContent);
}

bool zorynth::UIAssetEditor::CreateAsset(std::string_view folder,
                                         std::string_view name,
                                         std::string_view content) {
  const std::string path = WriteNewAsset(folder, name, content);
  if (path.empty()) {
    return false;
  }
  m_search.Get().SetString("");
  RequestOpen(path);
  if (IsOpen() && m_openedPath == path) {
    ShowStatus("Créé : " + path);
  }
  return true;
}

std::string zorynth::UIAssetEditor::WriteNewAsset(std::string_view folder,
                                                  std::string_view name,
                                                  std::string_view content) {
  if (!IsValidAssetName(name)) {
    ShowStatus("Nom invalide : minuscules, chiffres et _ uniquement");
    return {};
  }
  const std::string path =
      std::string(folder) + std::string(name) + std::string(UIExtension);
  std::error_code existsError;
  if (std::filesystem::exists(path, existsError) ||
      !m_assets->FindByPath<UIAsset>(path).GetKey().IsNull()) {
    ShowStatus("'" + path + "' existe déjà");
    return {};
  }
  if (m_assetList.Get().IsFull()) {
    ShowStatus("Trop d'UI assets listés : création impossible");
    return {};
  }
  if (!WriteFile(path, std::string(content))) {
    ShowStatus("Création impossible : '" + path + "' non inscriptible");
    return {};
  }
  const SoftAsset<UIAsset> asset = m_assets->RegisterFile<UIAsset>(path);
  m_assetList.Get().AddAsset(m_assets->GetPath(asset.GetKey()), *m_assets,
                             HandleOf<ZObject>(*this));
  return path;
}

void zorynth::UIAssetEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_saveButton.Get()) {
    Save();
    return;
  }
  if (&button == &m_newScreenButton.Get()) {
    CreateScreen(m_newAssetName.Get().GetTypedString());
    return;
  }
  if (&button == &m_newElementButton.Get()) {
    CreateElement(m_newAssetName.Get().GetTypedString());
    return;
  }
  if (&button == &m_addChildButton.Get()) {
    AddChildElement(m_childId.Get().GetTypedString(),
                    m_childType.Get().GetTypedString());
    return;
  }
  if (&button == &m_removeElementButton.Get()) {
    RemoveSelectedElement();
    return;
  }
  if (&button == &m_addSourceButton.Get()) {
    AddSource(m_childId.Get().GetTypedString(),
              m_childType.Get().GetTypedString());
    return;
  }
  const std::string_view path = m_assetList.Get().FindPath(button);
  if (!path.empty()) {
    RequestOpen(path);
  }
}

void zorynth::UIAssetEditor::OnFatal() {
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

void zorynth::UIAssetEditor::RequestOpen(std::string_view path) {
  if (m_isModified && m_discardConfirmationPath != path) {
    m_discardConfirmationPath = path;
    ShowStatus("Modifications non sauvegardées : cliquez à nouveau pour les "
               "abandonner");
    return;
  }
  Open(path);
}

void zorynth::UIAssetEditor::Reopen() {
  const int selectedIndex = FindSelectedNodeIndex();
  const std::string path = m_openedPath;
  if (!Open(path) || selectedIndex < 0 || selectedIndex >= m_treeNodeCount) {
    return;
  }
  m_tree.Get().Select(m_treeNodes[selectedIndex]);
}

int zorynth::UIAssetEditor::FindSelectedNodeIndex() const {
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] == selected) {
      return index;
    }
  }
  return -1;
}

void zorynth::UIAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_tree = FindPart<UITreeView>("tree");
  m_preview = FindPart<UIElement>("preview");
  m_inspector = FindPart<UIInspector>("inspector");
  m_saveButton = FindPart<UIButton>("save");
  m_search = FindPart<UITextField>("search");
  m_newAssetName = FindPart<UITextField>("new_asset_name");
  m_newScreenButton = FindPart<UIButton>("new_screen");
  m_newElementButton = FindPart<UIButton>("new_element");
  m_splitLayout.SetSplitters(FindPart<UISplitter>("sidebar_splitter"),
                             FindPart<UISplitter>("inspector_splitter"),
                             FindPart<UISplitter>("list_splitter"));
  m_splitLayout.AddPart(FindPart<UIElement>("sidebar"),
                        EditorSplitLayout::Role::Sidebar);
  m_splitLayout.AddPart(m_title, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_status, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_preview, EditorSplitLayout::Role::Center);
  m_splitLayout.AddPart(m_inspector, EditorSplitLayout::Role::Right);
  m_splitLayout.AddPart(m_assetList, EditorSplitLayout::Role::List);
  m_splitLayout.AddPart(m_tree, EditorSplitLayout::Role::BelowList);
  m_childId = FindPart<UITextField>("child_id");
  m_childType = FindPart<UITextField>("child_type");
  m_addChildButton = FindPart<UIButton>("add_child");
  m_removeElementButton = FindPart<UIButton>("remove_element");
  m_addSourceButton = FindPart<UIButton>("add_source");
  m_splitLayout.AddPart(FindPart<UIElement>("element_tools"),
                        EditorSplitLayout::Role::Right);
  m_addChildButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_removeElementButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_addSourceButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newScreenButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newElementButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_preview.Get().SetInteractive(false);
  m_preview.Get().SetEditTime(true);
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
    if (!ListAsset(catalog::UIs[index]->GetPath(), assets)) {
      return;
    }
  }
  assets.RegisterUnlistedFiles<UIAsset>(AssetFolder, UIExtension);
  for (std::size_t index = 0; index < assets.GetRuntimeFileCount(); index++) {
    const std::string_view path = assets.GetRuntimeFile(index);
    if (!assets.FindByPath<UIAsset>(path).GetKey().IsNull() &&
        !ListAsset(path, assets)) {
      return;
    }
  }
}

bool zorynth::UIAssetEditor::ListAsset(std::string_view path,
                                       AssetManager &assets) {
  if (path.starts_with(EditorAssetFolder)) {
    return true;
  }
  if (m_assetList.Get().IsFull()) {
    ShowStatus("Trop d'UI assets : seuls les " +
               std::to_string(EditorAssetList::MaxAssets) +
               " premiers sont listés");
    return false;
  }
  m_assetList.Get().AddAsset(path, assets, HandleOf<ZObject>(*this));
  return true;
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

zorynth::Handle<zorynth::UIElement> zorynth::UIAssetEditor::ShowPreview() {
  const SoftAsset<UIAsset> asset = m_assets->FindByPath<UIAsset>(m_openedPath);
  if (asset.GetKey().IsNull()) {
    ShowStatus("Aperçu impossible : l'asset n'est pas dans le catalogue");
    return {};
  }
  m_previewAsset = m_assets->Load(asset.GetKey());
  if (m_previewAsset->HasRootType()) {
    return m_previewAsset->Instantiate(m_preview.Get(), *m_assets);
  }
  const Handle<UIScreen> screen = m_preview.Get().AddChild<UIScreen>();
  m_previewAsset->ApplyTo(screen.Get(), *m_assets);
  return screen;
}

void zorynth::UIAssetEditor::RefreshModified() {
  if (!m_inspector.Get().ConsumeChange()) {
    return;
  }
  m_isModified = true;
  ShowStatus("Modifié, non sauvegardé");
  const int selectedIndex = FindSelectedNodeIndex();
  if (selectedIndex >= 0 && IsSourcesNode(selectedIndex)) {
    InspectSelection();
  }
}

void zorynth::UIAssetEditor::HandleShortcuts(const action::UI &actions) {
  if (actions.Save.IsPressedThisFrame()) {
    Save();
  }
  if (HasDescendantCapturingKeyboard()) {
    return;
  }
  if (actions.Copy.IsPressedThisFrame()) {
    CopySelectedElement();
  }
  if (actions.Paste.IsPressedThisFrame()) {
    PasteAsChild();
  }
  if (actions.Undo.IsPressedThisFrame()) {
    UndoChange();
  }
  if (actions.Redo.IsPressedThisFrame()) {
    RedoChange();
  }
}

void zorynth::UIAssetEditor::RecordHistory(const action::UI &actions) {
  const bool isEditing =
      actions.Click.GetValue() || HasDescendantCapturingKeyboard();
  if (IsOpen() && IsVisibleInHierarchy() && !isEditing) {
    m_history.Record(m_document.Format());
  }
}

bool zorynth::UIAssetEditor::UndoChange() {
  std::string text;
  if (!m_history.Undo(text)) {
    ShowStatus("Rien à annuler");
    return false;
  }
  return RestoreText(text, "Annulé et sauvegardé");
}

bool zorynth::UIAssetEditor::RedoChange() {
  std::string text;
  if (!m_history.Redo(text)) {
    ShowStatus("Rien à rétablir");
    return false;
  }
  return RestoreText(text, "Rétabli et sauvegardé");
}

bool zorynth::UIAssetEditor::RestoreText(const std::string &text,
                                         std::string_view message) {
  if (!m_document.TryLoadText(text)) {
    const std::string error = m_document.GetError();
    Reopen();
    ShowStatus(error);
    return false;
  }
  m_isModified = true;
  if (!Save()) {
    const std::string error = m_status.Get().GetString();
    Reopen();
    ShowStatus(error + " (document relu)");
    return false;
  }
  ShowStatus(message);
  return true;
}

void zorynth::UIAssetEditor::OnUpdate(const GameContext &context) {
  const action::UI &actions = context.Input.GetUIActionMap();
  if (IsVisibleInHierarchy()) {
    HandleShortcuts(actions);
  }
  m_splitLayout.Apply(GetRect().size.x, MinPreviewWidth);
  RefreshModified();
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  if (selected != m_inspectedNode) {
    m_inspectedNode = selected;
    InspectSelection();
  }
  SuggestChildTypes();
  RecordHistory(actions);
}

void zorynth::UIAssetEditor::SuggestChildTypes() {
  const Handle<UISuggestionList> suggestions =
      UISuggestionList::OpenWhileEditing(*this, m_childType);
  if (!suggestions.IsValid()) {
    return;
  }
  UISuggestionList &list = suggestions.Get();
  for (int index = 0; index < UIElementRegistry::GetCount(); index++) {
    list.AddSuggestion(UIElementRegistry::Get(index).Name);
  }
  for (std::size_t index = 0; index < catalog::UIs.size(); index++) {
    list.AddSuggestion(catalog::UIs[index]->GetPath());
  }
  for (int index = 0; index < DataSourceValueType::GetCount(); index++) {
    list.AddSuggestion(DataSourceValueType::Get(index).GetName());
  }
}

void zorynth::UIAssetEditor::InspectSelection() {
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (m_treeNodes[index] != m_inspectedNode) {
      continue;
    }
    if (IsSourcesNode(index)) {
      m_inspector.Get().InspectKeys(m_document, m_treeMappings[index]);
      return;
    }
    if (IsPassNode(index)) {
      InspectPass(index);
      return;
    }
    if (!m_treeElements[index].IsValid()) {
      m_inspector.Get().Clear();
      ShowStatus("Élément introuvable dans l'aperçu : rien à inspecter");
      return;
    }
    FieldNameCollector fields(*m_assets);
    m_treeElements[index].Get().Describe(fields);
    m_inspector.Get().Inspect(m_document, m_treeMappings[index], fields);
    UISourceList accessible;
    accessible.CollectAccessible(m_treeElements[index].Get());
    m_inspector.Get().SetSourceChoices(accessible);
    return;
  }
  m_inspector.Get().Clear();
}

void zorynth::UIAssetEditor::ClearTree() {
  m_tree.Get().Clear();
  m_inspector.Get().Clear();
  m_inspectedNode.Reset();
  for (int index = 0; index < m_treeNodeCount; index++) {
    m_treeNodes[index].Reset();
    m_treeMappings[index] = {};
    m_treeElements[index].Reset();
    m_treeParentIndices[index] = NoParentIndex;
    m_treeIds[index].clear();
    m_treeNodeKinds[index] = TreeNodeKind::Element;
  }
  m_treeNodeCount = 0;
}

void zorynth::UIAssetEditor::BuildTree(Handle<UIElement> previewRoot) {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de l'asset n'est pas un mapping");
    return;
  }
  const Handle<UITreeNode> rootNode =
      m_tree.Get().AddNode(FormatNodeLabel(RootLabel, root));
  const int rootIndex =
      RegisterTreeNode(rootNode, root, previewRoot, NoParentIndex, RootLabel);
  AddSourcesNode(rootNode, rootIndex);
  AddChildNodes(rootNode, rootIndex, root, previewRoot);
}

void zorynth::UIAssetEditor::AddChildNodes(Handle<UITreeNode> parent,
                                           int parentIndex, YamlNode element,
                                           Handle<UIElement> previewElement) {
  const YamlNode children = element.Find(ChildrenKey);
  if (!children.IsValid()) {
    return;
  }
  if (!children.IsMapping()) {
    ShowStatus(children.FormatError("'children' n'est pas un mapping"));
    return;
  }
  for (int index = 0; index < children.GetCount(); index++) {
    if (parent.Get().GetChildCount() >= MaxChildren ||
        m_treeNodeCount >= MaxTreeNodes) {
      ShowStatus("Arbre tronqué : trop d'éléments à afficher");
      return;
    }
    const std::string_view id = children.GetKey(index).GetScalar();
    const YamlNode child = children.GetValue(index);
    const Handle<UITreeNode> node =
        parent.Get().AddNode(FormatNodeLabel(id, child));
    if (child.IsMapping()) {
      const Handle<UIElement> previewChild =
          FindDirectChild(previewElement, id);
      const int nodeIndex =
          RegisterTreeNode(node, child, previewChild, parentIndex, id);
      AddSourcesNode(node, nodeIndex);
      AddPassNode(node, nodeIndex);
      AddChildNodes(node, nodeIndex, child, previewChild);
    }
  }
}

int zorynth::UIAssetEditor::RegisterTreeNode(Handle<UITreeNode> node,
                                             YamlNode mapping,
                                             Handle<UIElement> previewElement,
                                             int parentIndex,
                                             std::string_view id) {
  m_treeNodes[m_treeNodeCount] = node;
  m_treeMappings[m_treeNodeCount] = mapping;
  m_treeElements[m_treeNodeCount] = previewElement;
  m_treeParentIndices[m_treeNodeCount] = parentIndex;
  m_treeIds[m_treeNodeCount] = id;
  m_treeNodeCount++;
  return m_treeNodeCount - 1;
}

int zorynth::UIAssetEditor::FindChildNodeIndex(int parentIndex,
                                               std::string_view id) const {
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (IsElementNode(index) && m_treeParentIndices[index] == parentIndex &&
        m_treeIds[index] == id) {
      return index;
    }
  }
  return NoParentIndex;
}

void zorynth::UIAssetEditor::AddSourcesNode(Handle<UITreeNode> elementNode,
                                            int elementIndex) {
  const YamlNode sources =
      m_treeMappings[elementIndex].Find(UILayout::SourcesKey);
  if (!sources.IsValid()) {
    return;
  }
  if (!sources.IsMapping()) {
    ShowStatus(sources.FormatError("'sources' n'est pas un mapping"));
    return;
  }
  if (elementNode.Get().GetChildCount() >= MaxChildren ||
      m_treeNodeCount >= MaxTreeNodes) {
    ShowStatus("Arbre tronqué : trop d'éléments à afficher");
    return;
  }
  const int index =
      RegisterTreeNode(elementNode.Get().AddNode(SourcesLabel), sources, {},
                       elementIndex, UILayout::SourcesKey);
  m_treeNodeKinds[index] = TreeNodeKind::Sources;
}

void zorynth::UIAssetEditor::AddPassNode(Handle<UITreeNode> elementNode,
                                         int elementIndex) {
  if (!IsInstance(m_treeMappings[elementIndex])) {
    return;
  }
  if (elementNode.Get().GetChildCount() >= MaxChildren ||
      m_treeNodeCount >= MaxTreeNodes) {
    ShowStatus("Arbre tronqué : trop d'éléments à afficher");
    return;
  }
  const int index = RegisterTreeNode(
      elementNode.Get().AddNode(PassLabel), m_treeMappings[elementIndex],
      m_treeElements[elementIndex], elementIndex, UILayout::PassKey);
  m_treeNodeKinds[index] = TreeNodeKind::Pass;
}

void zorynth::UIAssetEditor::InspectPass(int index) {
  if (!m_treeElements[index].IsValid()) {
    m_inspector.Get().Clear();
    ShowStatus("Instance introuvable dans l'aperçu : sources inconnues");
    return;
  }
  const YamlNode pass = m_treeMappings[index].Find(UILayout::PassKey);
  if (pass.IsValid() && !pass.IsMapping()) {
    m_inspector.Get().Clear();
    ShowStatus(pass.FormatError("'pass' n'est pas un mapping"));
    return;
  }
  UISourceList declared;
  declared.CollectDeclared(m_treeElements[index].Get());
  if (declared.GetCount() == 0) {
    ShowStatus("L'asset instancié ne déclare aucune source");
  }
  m_inspector.Get().InspectEntries(m_document, m_treeMappings[index],
                                   UILayout::PassKey, declared);
  const Handle<UIElement> scope = m_treeElements[index].Get().GetParent();
  if (scope.IsValid()) {
    UISourceList accessible;
    accessible.CollectAccessible(scope.Get());
    m_inspector.Get().SetSourceChoices(accessible);
  }
}

bool zorynth::UIAssetEditor::IsInstance(YamlNode element) const {
  const YamlNode type = element.Find(TypeKey);
  return type.IsValid() && type.IsScalar() &&
         !m_assets->FindByPath<UIAsset>(type.GetScalar()).GetKey().IsNull();
}

int zorynth::UIAssetEditor::FindSourcesNodeIndex(int elementIndex) const {
  for (int index = 0; index < m_treeNodeCount; index++) {
    if (IsSourcesNode(index) && m_treeParentIndices[index] == elementIndex) {
      return index;
    }
  }
  return NoParentIndex;
}

bool zorynth::UIAssetEditor::IsKnownElementType(std::string_view type) const {
  return UIElementRegistry::Find(type) != nullptr ||
         !m_assets->FindByPath<UIAsset>(type).GetKey().IsNull();
}

bool zorynth::UIAssetEditor::AddChildElement(std::string_view id,
                                             std::string_view type) {
  const int parentIndex = FindSelectedNodeIndex();
  if (parentIndex < 0) {
    ShowStatus("Sélectionnez l'élément parent dans l'arbre");
    return false;
  }
  if (!IsElementNode(parentIndex)) {
    ShowStatus("Sélectionnez un élément de l'arbre pour lui ajouter un enfant");
    return false;
  }
  if (!IsValidAssetName(id)) {
    ShowStatus("Id invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  if (!IsKnownElementType(type)) {
    ShowStatus("Type inconnu : '" + std::string(type) +
               "' (classe d'élément ou chemin d'UI asset)");
    return false;
  }
  const YamlNode parent = m_treeMappings[parentIndex];
  YamlNode children = parent.Find(ChildrenKey);
  const bool hasCreatedChildren = !children.IsValid();
  if (hasCreatedChildren) {
    children = m_document.AddMapping(parent, ChildrenKey);
  } else if (!children.IsMapping()) {
    ShowStatus(children.FormatError("'children' n'est pas un mapping"));
    return false;
  }
  if (children.Find(id).IsValid()) {
    ShowStatus("'" + std::string(id) + "' existe déjà dans ce parent");
    return false;
  }
  const YamlNode child = m_document.AddMapping(children, id);
  m_document.SetScalarValue(child, TypeKey, type);
  m_isModified = true;
  if (!Save()) {
    m_document.RemoveKey(children, id);
    if (hasCreatedChildren) {
      m_document.RemoveKey(parent, ChildrenKey);
    }
    return false;
  }
  const int childIndex = FindChildNodeIndex(FindSelectedNodeIndex(), id);
  if (childIndex >= 0) {
    m_tree.Get().Select(m_treeNodes[childIndex]);
  }
  ShowStatus("Ajouté et sauvegardé : " + std::string(id));
  return true;
}

bool zorynth::UIAssetEditor::RemoveSelectedElement() {
  const int index = FindSelectedNodeIndex();
  if (index < 0) {
    ShowStatus("Sélectionnez l'élément à supprimer dans l'arbre");
    return false;
  }
  const int parentIndex = m_treeParentIndices[index];
  if (parentIndex == NoParentIndex) {
    ShowStatus("La racine ne peut pas être supprimée");
    return false;
  }
  if (IsSourcesNode(index)) {
    ShowStatus("Videz une ligne de l'inspecteur pour supprimer une source");
    return false;
  }
  if (IsPassNode(index)) {
    ShowStatus(
        "Videz une ligne de l'inspecteur pour ne plus passer une source");
    return false;
  }
  const std::string id = m_treeIds[index];
  const YamlNode children = m_treeMappings[parentIndex].Find(ChildrenKey);
  m_document.RemoveKey(children, id);
  m_tree.Get().Select(m_treeNodes[parentIndex]);
  m_isModified = true;
  if (!Save()) {
    const std::string error = m_status.Get().GetString();
    Reopen();
    ShowStatus(error + " (suppression annulée, document relu)");
    return false;
  }
  ShowStatus("Supprimé et sauvegardé : " + id);
  return true;
}

bool zorynth::UIAssetEditor::CopySelectedElement() {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !IsElementNode(index)) {
    ShowStatus("Sélectionnez un élément à copier");
    return false;
  }
  m_copiedId = m_treeIds[index];
  m_copiedText = m_document.FormatInline(m_treeMappings[index]);
  CopyToClipboard(m_copiedText);
  ShowStatus("Copié : " + m_copiedId);
  return true;
}

bool zorynth::UIAssetEditor::PasteAsChild() {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !IsElementNode(index)) {
    ShowStatus("Sélectionnez l'élément parent dans l'arbre");
    return false;
  }
  const std::string text = ReadClipboard();
  const std::string baseId = text == m_copiedText && !m_copiedId.empty()
                                 ? m_copiedId
                                 : std::string(DefaultPastedId);
  return InsertElement(index, baseId, text);
}

bool zorynth::UIAssetEditor::DuplicateSelectedElement() {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !IsElementNode(index) ||
      m_treeParentIndices[index] == NoParentIndex) {
    ShowStatus("Sélectionnez un élément autre que la racine à dupliquer");
    return false;
  }
  const std::string id = m_treeIds[index];
  return InsertElement(m_treeParentIndices[index], id,
                       m_document.FormatInline(m_treeMappings[index]));
}

bool zorynth::UIAssetEditor::RenameSelectedElement(std::string_view id) {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !IsElementNode(index) ||
      m_treeParentIndices[index] == NoParentIndex) {
    ShowStatus("Sélectionnez un élément autre que la racine à renommer");
    return false;
  }
  if (!IsValidAssetName(id)) {
    ShowStatus("Id invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  const YamlNode children =
      m_treeMappings[m_treeParentIndices[index]].Find(ChildrenKey);
  if (children.Find(id).IsValid()) {
    ShowStatus("'" + std::string(id) + "' existe déjà dans ce parent");
    return false;
  }
  const std::string oldId = m_treeIds[index];
  m_document.RenameKey(children, oldId, id);
  m_isModified = true;
  if (!Save()) {
    m_document.RenameKey(children, id, oldId);
    return false;
  }
  ShowStatus("Renommé et sauvegardé : " + oldId + " -> " + std::string(id));
  return true;
}

bool zorynth::UIAssetEditor::ConvertSelectedToAsset(std::string_view name) {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !IsElementNode(index) ||
      m_treeParentIndices[index] == NoParentIndex) {
    ShowStatus("Sélectionnez un élément autre que la racine à convertir");
    return false;
  }
  const YamlNode element = m_treeMappings[index];
  const std::string path = WriteNewAsset(
      ElementFolder, name, FormatAssetContent(m_document, element));
  if (path.empty()) {
    return false;
  }
  const std::string id = m_treeIds[index];
  const YamlNode children =
      m_treeMappings[m_treeParentIndices[index]].Find(ChildrenKey);
  const std::string previous = m_document.FormatInline(element);
  m_document.SetValueFromText(children, id, "{type: " + path + "}");
  m_isModified = true;
  if (!Save()) {
    const std::string error = m_status.Get().GetString();
    m_document.SetValueFromText(children, id, previous);
    m_assetList.Get().RemoveAsset(
        m_assets->GetPath(m_assets->FindByPath<UIAsset>(path).GetKey()));
    std::error_code removeError;
    std::filesystem::remove(path, removeError);
    ShowStatus(error + " (conversion annulée)");
    return false;
  }
  ShowStatus("Converti en " + path + " et sauvegardé");
  return true;
}

void zorynth::UIAssetEditor::OnContextAction(int action) {
  if (action < 0 || action >= m_contextActionCount) {
    return;
  }
  switch (m_contextActions[action]) {
  case ContextAction::Copy:
    CopySelectedElement();
    break;
  case ContextAction::PasteAsChild:
    PasteAsChild();
    break;
  case ContextAction::Duplicate:
    DuplicateSelectedElement();
    break;
  case ContextAction::Rename:
    RenameSelectedElement(m_childId.Get().GetTypedString());
    break;
  case ContextAction::Remove:
    RemoveSelectedElement();
    break;
  case ContextAction::ConvertToAsset:
    ConvertSelectedToAsset(m_childId.Get().GetTypedString());
    break;
  case ContextAction::AddSource:
    AddSource(m_childId.Get().GetTypedString(),
              m_childType.Get().GetTypedString());
    break;
  }
}

bool zorynth::UIAssetEditor::OnContextClick(UIElement &target,
                                            sf::Vector2f point) {
  const Handle<UITreeNode> node = m_tree.Get().FindNodeOf(target);
  const Handle<UIContextMenu> menu = UIContextMenu::FindFrom(*this);
  if (!node.IsValid() || !menu.IsValid()) {
    return false;
  }
  m_tree.Get().Select(node);
  const int index = FindSelectedNodeIndex();
  if (index < 0 || IsPassNode(index)) {
    return false;
  }
  m_contextActionCount = 0;
  menu.Get().Open(point, HandleOf<ZObject>(*this));
  AddContextAction(menu.Get(), "Ajouter une source (id et type saisis)",
                   ContextAction::AddSource);
  if (IsSourcesNode(index)) {
    return true;
  }
  AddContextAction(menu.Get(), "Copier", ContextAction::Copy);
  AddContextAction(menu.Get(), "Coller comme enfant",
                   ContextAction::PasteAsChild);
  if (m_treeParentIndices[index] != NoParentIndex) {
    AddContextAction(menu.Get(), "Dupliquer", ContextAction::Duplicate);
    AddContextAction(menu.Get(), "Renommer avec l'id saisi",
                     ContextAction::Rename);
    AddContextAction(menu.Get(), "Convertir en asset (nommé par l'id saisi)",
                     ContextAction::ConvertToAsset);
    AddContextAction(menu.Get(), "Supprimer", ContextAction::Remove);
  }
  return true;
}

void zorynth::UIAssetEditor::DrawOverlay(sf::RenderTarget &target,
                                         sf::RenderStates states) const {
  const int index = FindSelectedNodeIndex();
  if (index < 0 || !m_treeElements[index].IsValid() || !m_preview.IsValid()) {
    return;
  }
  const std::optional<sf::FloatRect> visibleRect =
      m_treeElements[index].Get().GetRect().findIntersection(
          m_preview.Get().GetRect());
  if (!visibleRect.has_value()) {
    return;
  }
  sf::RectangleShape outline(visibleRect->size);
  outline.setPosition(visibleRect->position);
  outline.setFillColor(sf::Color::Transparent);
  outline.setOutlineColor(SelectionOutlineColor);
  outline.setOutlineThickness(-SelectionOutlineThickness);
  target.draw(outline, states);
}

void zorynth::UIAssetEditor::AddContextAction(UIContextMenu &menu,
                                              std::string_view label,
                                              ContextAction action) {
  m_contextActions[m_contextActionCount] = action;
  m_contextActionCount++;
  menu.AddAction(label);
}

bool zorynth::UIAssetEditor::InsertElement(int parentIndex,
                                           std::string_view baseId,
                                           const std::string &text) {
  const YamlNode parent = m_treeMappings[parentIndex];
  YamlNode children = parent.Find(ChildrenKey);
  const bool hasCreatedChildren = !children.IsValid();
  if (hasCreatedChildren) {
    children = m_document.AddMapping(parent, ChildrenKey);
  } else if (!children.IsMapping()) {
    ShowStatus(children.FormatError("'children' n'est pas un mapping"));
    return false;
  }
  const std::string id = FindFreeKey(children, baseId);
  const bool isPasted = m_document.SetValueFromText(children, id, text) &&
                        children.Find(id).IsMapping();
  if (isPasted) {
    m_isModified = true;
  }
  if (!isPasted || !Save()) {
    m_document.RemoveKey(children, id);
    if (hasCreatedChildren) {
      m_document.RemoveKey(parent, ChildrenKey);
    }
    if (!isPasted) {
      ShowStatus("Le presse-papiers ne contient pas un élément d'UI");
    }
    return false;
  }
  ShowStatus("Collé et sauvegardé : " + id);
  return true;
}

bool zorynth::UIAssetEditor::AddSource(std::string_view name,
                                       std::string_view type) {
  const int selectedIndex = FindSelectedNodeIndex();
  if (selectedIndex < 0) {
    ShowStatus("Sélectionnez l'élément qui déclare la source dans l'arbre");
    return false;
  }
  if (!DataSourceDeclaration::IsValidName(name)) {
    ShowStatus("Nom de source invalide : minuscules, chiffres, _ et . "
               "uniquement");
    return false;
  }
  if (DataSourceValueType::Find(type) == nullptr) {
    ShowStatus("Type de source inconnu : '" + std::string(type) + "' (" +
               ListValueTypeNames() + ")");
    return false;
  }
  const int elementIndex = IsElementNode(selectedIndex)
                               ? selectedIndex
                               : m_treeParentIndices[selectedIndex];
  const YamlNode element = m_treeMappings[elementIndex];
  YamlNode sources = element.Find(UILayout::SourcesKey);
  const bool hasCreatedSources = !sources.IsValid();
  if (hasCreatedSources) {
    sources = m_document.AddMapping(element, UILayout::SourcesKey);
  } else if (!sources.IsMapping()) {
    ShowStatus(sources.FormatError("'sources' n'est pas un mapping"));
    return false;
  }
  if (sources.Find(name).IsValid()) {
    ShowStatus("La source '" + std::string(name) + "' existe déjà");
    return false;
  }
  m_document.SetScalarValue(sources, name, type);
  m_isModified = true;
  if (!Save()) {
    m_document.RemoveKey(sources, name);
    if (hasCreatedSources) {
      m_document.RemoveKey(element, UILayout::SourcesKey);
    }
    return false;
  }
  const int sourcesIndex = FindSourcesNodeIndex(elementIndex);
  if (sourcesIndex >= 0) {
    m_tree.Get().Select(m_treeNodes[sourcesIndex]);
  }
  ShowStatus("Source ajoutée et sauvegardée : " + std::string(name));
  return true;
}
