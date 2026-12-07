#include "editor/UIAssetEditor.h"
#include "assets/AssetManager.h"
#include "assets/SoftAsset.h"
#include "assets/UIAsset.h"
#include "assets/UILayout.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/GameContext.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UIScreen.h"
#include "ui/UIScrollView.h"
#include "ui/UISourceList.h"
#include "ui/UISplitter.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "ui/UITreeNode.h"
#include "ui/UITreeView.h"
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

namespace {
REGISTER_UI_ELEMENT(UIAssetEditor);

constexpr float AssetButtonHeight = 28.f;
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

constexpr std::string_view CurrentExecutable = "/proc/self/exe";
constexpr std::string_view ValidationArguments = " --validate 2>&1";
constexpr std::string_view FatalMarker = "FATAL: ";
constexpr std::string_view BackupExtension = ".backup";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view UIExtension = ".ui.yaml";
constexpr std::string_view ScreenFolder = "assets/screens/";
constexpr std::string_view ElementFolder = "assets/ui/";
constexpr std::string_view NewScreenContent = "children: {}\n";
constexpr std::string_view NewElementContent = "type: UIElement\n";

constexpr int NoParentIndex = -1;

bool IsValidAssetName(std::string_view name) {
  if (name.empty()) {
    return false;
  }
  for (std::size_t index = 0; index < name.size(); index++) {
    const char character = name[index];
    const bool isAllowed = (character >= 'a' && character <= 'z') ||
                           (character >= '0' && character <= '9') ||
                           character == '_';
    if (!isAllowed) {
      return false;
    }
  }
  return true;
}
constexpr std::size_t ReadChunkSize = 4096;

bool ReadFile(const std::string &path, std::string &content) {
  std::FILE *file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  content.clear();
  char buffer[ReadChunkSize];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, ReadChunkSize, file)) > 0) {
    content.append(buffer, count);
  }
  const bool isRead = std::ferror(file) == 0;
  std::fclose(file);
  return isRead;
}

bool WriteFile(const std::string &path, const std::string &content) {
  std::FILE *file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return false;
  }
  const bool isWritten =
      std::fwrite(content.data(), 1, content.size(), file) == content.size();
  return std::fclose(file) == 0 && isWritten;
}

std::string ExtractFatalMessage(const std::string &output) {
  const std::size_t start = output.find(FatalMarker);
  if (start == std::string::npos) {
    return output.empty() ? "validation impossible" : output;
  }
  const std::size_t messageStart = start + FatalMarker.size();
  return output.substr(messageStart,
                       output.find('\n', messageStart) - messageStart);
}

bool ValidateAssets(std::string &error) {
  std::error_code readError;
  const std::filesystem::path executable =
      std::filesystem::read_symlink(CurrentExecutable, readError);
  if (readError) {
    error = "validation impossible : binaire introuvable";
    return false;
  }
  const std::string command =
      "'" + executable.string() + "'" + std::string(ValidationArguments);
  std::FILE *process = popen(command.c_str(), "r");
  if (process == nullptr) {
    error = "validation impossible";
    return false;
  }
  std::string output;
  char buffer[ReadChunkSize];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, ReadChunkSize, process)) > 0) {
    output.append(buffer, count);
  }
  if (pclose(process) == 0) {
    return true;
  }
  error = ExtractFatalMessage(output);
  return false;
}

char ToLower(char character) {
  return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
}

bool ContainsIgnoringCase(std::string_view text, std::string_view pattern) {
  if (pattern.size() > text.size()) {
    return false;
  }
  for (std::size_t start = 0; start + pattern.size() <= text.size(); start++) {
    std::size_t matched = 0;
    while (matched < pattern.size() &&
           ToLower(text[start + matched]) == ToLower(pattern[matched])) {
      matched++;
    }
    if (matched == pattern.size()) {
      return true;
    }
  }
  return false;
}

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
  if (!IsValidAssetName(name)) {
    ShowStatus("Nom invalide : minuscules, chiffres et _ uniquement");
    return false;
  }
  const std::string path =
      std::string(folder) + std::string(name) + std::string(UIExtension);
  std::error_code existsError;
  if (std::filesystem::exists(path, existsError) ||
      !m_assets->FindByPath<UIAsset>(path).GetKey().IsNull()) {
    ShowStatus("'" + path + "' existe déjà");
    return false;
  }
  if (m_assetCount >= MaxListedAssets) {
    ShowStatus("Trop d'UI assets listés : création impossible");
    return false;
  }
  if (!WriteFile(path, std::string(content))) {
    ShowStatus("Création impossible : '" + path + "' non inscriptible");
    return false;
  }
  const SoftAsset<UIAsset> asset = m_assets->RegisterFile<UIAsset>(path);
  AddAssetButton(m_assets->GetPath(asset.GetKey()), *m_assets);
  m_search.Get().SetString("");
  RequestOpen(path);
  if (IsOpen() && m_openedPath == path) {
    ShowStatus("Créé : " + path);
  }
  return true;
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
  for (int index = 0; index < m_assetCount; index++) {
    if (&m_assetButtons[index].Get() == &button) {
      RequestOpen(m_assetPaths[index]);
      return;
    }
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

void zorynth::UIAssetEditor::FilterAssets() {
  const std::string filter = m_search.Get().GetTypedString();
  if (filter == m_appliedFilter) {
    return;
  }
  m_appliedFilter = filter;
  for (int index = 0; index < m_assetCount; index++) {
    m_assetButtons[index].Get().SetVisible(
        ContainsIgnoringCase(m_assetPaths[index], filter));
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
  m_assetList = FindPart<UIScrollView>("asset_list");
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
  m_sidebarSplitter = FindPart<UISplitter>("sidebar_splitter");
  m_inspectorSplitter = FindPart<UISplitter>("inspector_splitter");
  m_listSplitter = FindPart<UISplitter>("list_splitter");
  m_sidebarPart = AddResizedPart(FindPart<UIElement>("sidebar"));
  m_titlePart = AddResizedPart(m_title);
  m_statusPart = AddResizedPart(m_status);
  m_previewPart = AddResizedPart(m_preview);
  m_inspectorPart = AddResizedPart(m_inspector);
  m_assetListPart = AddResizedPart(m_assetList);
  m_treePart = AddResizedPart(m_tree);
  m_childId = FindPart<UITextField>("child_id");
  m_childType = FindPart<UITextField>("child_type");
  m_addChildButton = FindPart<UIButton>("add_child");
  m_removeElementButton = FindPart<UIButton>("remove_element");
  m_addSourceButton = FindPart<UIButton>("add_source");
  m_elementToolsPart = AddResizedPart(FindPart<UIElement>("element_tools"));
  m_addChildButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_removeElementButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_addSourceButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newScreenButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newElementButton.Get().Subscribe(HandleOf<ZObject>(*this));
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

int zorynth::UIAssetEditor::AddResizedPart(Handle<UIElement> element) {
  if (m_resizedPartCount >= MaxResizedParts) {
    Fatal("UIAssetEditor::AddResizedPart: too many resized parts");
  }
  ResizedPart &part = m_resizedParts[m_resizedPartCount];
  part.Element = element;
  part.BasePosition = element.Get().GetPosition();
  part.BaseSize = element.Get().GetSize();
  m_resizedPartCount++;
  return m_resizedPartCount - 1;
}

void zorynth::UIAssetEditor::ResizePart(int index, sf::Vector2f positionDelta,
                                        sf::Vector2f sizeDelta) {
  ResizedPart &part = m_resizedParts[index];
  part.Element.Get().SetPosition(part.BasePosition + positionDelta);
  part.Element.Get().SetSize(part.BaseSize + sizeDelta);
}

void zorynth::UIAssetEditor::ApplySplitters() {
  KeepPreviewWidth();
  const float sidebar = m_sidebarSplitter.Get().GetOffset();
  const float inspector = m_inspectorSplitter.Get().GetOffset();
  const float list = m_listSplitter.Get().GetOffset();
  ResizePart(m_sidebarPart, {}, {sidebar, 0.f});
  ResizePart(m_titlePart, {sidebar, 0.f}, {-sidebar, 0.f});
  ResizePart(m_statusPart, {sidebar, 0.f}, {-sidebar, 0.f});
  ResizePart(m_previewPart, {sidebar, 0.f}, {inspector - sidebar, 0.f});
  ResizePart(m_inspectorPart, {}, {-inspector, 0.f});
  ResizePart(m_elementToolsPart, {}, {-inspector, 0.f});
  ResizePart(m_assetListPart, {}, {0.f, list});
  ResizePart(m_treePart, {0.f, list}, {0.f, -list});
}

void zorynth::UIAssetEditor::KeepPreviewWidth() {
  const float baseWidth =
      GetRect().size.x + m_resizedParts[m_previewPart].BaseSize.x;
  UISplitter &sidebar = m_sidebarSplitter.Get();
  UISplitter &inspector = m_inspectorSplitter.Get();
  const float missing = MinPreviewWidth - (baseWidth + inspector.GetOffset() -
                                           sidebar.GetOffset());
  if (missing <= 0.f) {
    return;
  }
  const float sidebarBefore = sidebar.GetOffset();
  sidebar.SetOffset(sidebarBefore - missing);
  const float remaining = missing - (sidebarBefore - sidebar.GetOffset());
  inspector.SetOffset(inspector.GetOffset() + remaining);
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
  if (m_assetCount >= MaxListedAssets) {
    ShowStatus("Trop d'UI assets : seuls les " +
               std::to_string(MaxListedAssets) + " premiers sont listés");
    return false;
  }
  AddAssetButton(path, assets);
  return true;
}

void zorynth::UIAssetEditor::AddAssetButton(std::string_view path,
                                            AssetManager &assets) {
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::EditorEditorButtonUI.GetKey());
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

void zorynth::UIAssetEditor::OnUpdate(const GameContext &) {
  ApplySplitters();
  RefreshModified();
  FilterAssets();
  const Handle<UITreeNode> selected = m_tree.Get().GetSelected();
  if (selected != m_inspectedNode) {
    m_inspectedNode = selected;
    InspectSelection();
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
  const YamlNode source = m_document.AddMapping(sources, name);
  m_document.SetScalarValue(source, UILayout::TypeKey, type);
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
