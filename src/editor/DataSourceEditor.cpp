#include "editor/DataSourceEditor.h"
#include "assets/AssetKey.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "editor/EditorFiles.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UISplitter.h"
#include "ui/UISuggestionList.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <cstdio>
#include <filesystem>
#include <system_error>

namespace {
REGISTER_UI_ELEMENT(DataSourceEditor);

constexpr std::string_view NoSourceTitle = "Aucune data source sélectionnée";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view SourcesExtension = ".sources.yaml";
constexpr std::string_view TypeKey = "type";
constexpr std::string_view FilterKey = "filter";
constexpr std::string_view ValueKey = "value";
constexpr std::string_view FilteredTypeName = "filtre";
constexpr std::string_view UnknownTypeName = "?";
constexpr std::string_view BackupExtension = ".backup";

std::string_view
FindCodeTypeName(const zorynth::DataSourceDeclaration &declaration) {
  const zorynth::DataSourceValueType *type =
      zorynth::DataSourceValueType::FindByValueType(declaration.GetValueType());
  return type == nullptr ? UnknownTypeName : type->GetName();
}

std::string_view FindYamlTypeName(zorynth::YamlNode description) {
  if (!description.IsMapping()) {
    return UnknownTypeName;
  }
  const zorynth::YamlNode type = description.Find(TypeKey);
  if (type.IsValid() && type.IsScalar()) {
    return type.GetScalar();
  }
  return description.Find(FilterKey).IsValid() ? FilteredTypeName
                                               : UnknownTypeName;
}
} // namespace

bool zorynth::DataSourceEditor::IsDeclaredInCode(int index) const {
  return index >= 0 && index < m_sourceCount && m_origins[index] == CodeOrigin;
}

bool zorynth::DataSourceEditor::Save() {
  RefreshModified();
  if (m_openedFile.empty()) {
    ShowStatus("Aucune data source modifiable ouverte");
    return false;
  }
  std::string original;
  if (!ReadFile(m_openedFile, original)) {
    ShowStatus("Sauvegarde impossible : '" + m_openedFile + "' illisible");
    return false;
  }
  if (!m_document.TrySave(m_openedFile)) {
    ShowStatus(m_document.GetError());
    return false;
  }
  std::string error;
  if (!ValidateAssets(error)) {
    WriteFile(m_openedFile, original);
    ShowStatus("Sauvegarde annulée, data source invalide : " + error);
    return false;
  }
  m_isModified = false;
  RefreshTypeNames();
  InspectSelected();
  ShowStatus("Sauvegardé");
  return true;
}

bool zorynth::DataSourceEditor::CreateSource(std::string_view name,
                                             std::string_view type,
                                             std::string_view file) {
  RefreshModified();
  if (!CheckNewSource(name, type, file)) {
    return false;
  }
  const std::string path(file);
  if (m_isModified && path != m_openedFile) {
    ShowStatus("Sauvegardez d'abord les modifications de " + m_openedFile);
    return false;
  }
  std::error_code error;
  if (!std::filesystem::exists(path, error)) {
    if (!WriteNewSourcesFile(path, name, type) || !OpenFile(path) ||
        !AddSource(name, type, path)) {
      return false;
    }
    Select(m_sourceCount - 1);
    ShowStatus("Créée dans " + path);
    return true;
  }
  if (path != m_openedFile && !OpenFile(path)) {
    return false;
  }
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    ShowStatus("La racine de '" + path + "' n'est pas un mapping");
    return false;
  }
  const YamlNode description = m_document.AddMapping(root, name);
  m_document.SetValueFromText(description, TypeKey, type);
  if (!AddSource(name, type, path)) {
    return false;
  }
  Select(m_sourceCount - 1);
  m_isModified = true;
  return Save();
}

bool zorynth::DataSourceEditor::DeleteSelected() {
  RefreshModified();
  if (m_selected < 0 || m_isRemoved[m_selected]) {
    ShowStatus("Aucune data source sélectionnée");
    return false;
  }
  if (IsDeclaredInCode(m_selected)) {
    ShowStatus("Une data source déclarée en C++ ne peut pas être supprimée");
    return false;
  }
  if (m_isModified) {
    ShowStatus("Sauvegardez d'abord les modifications en cours");
    return false;
  }
  const int deleted = m_selected;
  m_document.RemoveKey(m_document.GetRoot(), m_names[deleted]);
  m_isModified = true;
  if (!Save()) {
    OpenFile(m_origins[deleted]);
    return false;
  }
  m_isRemoved[deleted] = true;
  m_sourceList.Get().RemoveAsset(m_labels[deleted]);
  m_selected = -1;
  m_inspector.Get().Clear();
  m_title.Get().SetString(NoSourceTitle);
  ShowStatus("Supprimée : " + m_names[deleted]);
  return true;
}

void zorynth::DataSourceEditor::OnFatal() {
  const bool hasPendingChange =
      m_inspector.IsValid() && m_inspector.Get().ConsumeChange();
  if (m_openedFile.empty() || (!m_isModified && !hasPendingChange)) {
    return;
  }
  const std::string backupPath = m_openedFile + std::string(BackupExtension);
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

void zorynth::DataSourceEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_saveButton.Get()) {
    Save();
    return;
  }
  if (&button == &m_deleteButton.Get()) {
    DeleteSelected();
    return;
  }
  if (&button == &m_newButton.Get()) {
    CreateSource(m_newName.Get().GetTypedString(),
                 m_newType.Get().GetTypedString(),
                 m_newFile.Get().GetTypedString());
    return;
  }
  const std::string_view label = m_sourceList.Get().FindPath(button);
  for (int index = 0; index < m_sourceCount; index++) {
    if (label.data() == m_labels[index].data()) {
      RequestSelect(index);
      return;
    }
  }
}

void zorynth::DataSourceEditor::OnInitialize(const GameContext &context) {
  m_sourceList = FindPart<EditorAssetList>("source_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_inspector = FindPart<UIInspector>("inspector");
  m_saveButton = FindPart<UIButton>("save");
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newName = FindPart<UITextField>("new_name");
  m_newType = FindPart<UITextField>("new_type");
  m_newFile = FindPart<UITextField>("new_file");
  m_newButton = FindPart<UIButton>("new_source");
  m_newButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_deleteButton = FindPart<UIButton>("delete_source");
  m_deleteButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
  m_title.Get().SetString(NoSourceTitle);
  ListSources();
  SetupSplitLayout();
}

void zorynth::DataSourceEditor::SetupSplitLayout() {
  m_splitLayout.SetSplitters(FindPart<UISplitter>("sidebar_splitter"), {}, {});
  m_splitLayout.AddPart(FindPart<UIElement>("sidebar"),
                        EditorSplitLayout::Role::Sidebar);
  m_splitLayout.AddPart(m_title, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_status, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_inspector, EditorSplitLayout::Role::BesideSidebar);
}

void zorynth::DataSourceEditor::HandleShortcuts(const action::UI &actions) {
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

void zorynth::DataSourceEditor::RecordHistory(const action::UI &actions) {
  const bool isEditing =
      actions.Click.GetValue() || HasDescendantCapturingKeyboard();
  if (!m_openedFile.empty() && IsVisibleInHierarchy() && !isEditing) {
    m_history.Record(m_document.Format());
  }
}

bool zorynth::DataSourceEditor::UndoChange() {
  std::string text;
  if (!m_history.Undo(text)) {
    ShowStatus("Rien à annuler");
    return false;
  }
  RestoreText(text);
  ShowStatus("Annulé, non sauvegardé");
  return true;
}

bool zorynth::DataSourceEditor::RedoChange() {
  std::string text;
  if (!m_history.Redo(text)) {
    ShowStatus("Rien à rétablir");
    return false;
  }
  RestoreText(text);
  ShowStatus("Rétabli, non sauvegardé");
  return true;
}

void zorynth::DataSourceEditor::RestoreText(const std::string &text) {
  m_inspector.Get().Clear();
  if (!m_document.TryLoadText(text)) {
    ShowStatus(m_document.GetError());
    return;
  }
  if (m_selected >= 0) {
    InspectSelected();
  }
  m_isModified = true;
}

void zorynth::DataSourceEditor::OnUpdate(const GameContext &context) {
  const action::UI &actions = context.Input.GetUIActionMap();
  if (IsVisibleInHierarchy()) {
    HandleShortcuts(actions);
  }
  m_splitLayout.Apply(GetRect().size.x,
                      EditorSplitLayout::DefaultMinCenterWidth);
  m_sourceList.Get().Filter(m_search.Get().GetTypedString());
  RefreshModified();
  SuggestValueTypes();
  RecordHistory(actions);
}

template <typename T>
zorynth::Handle<T> zorynth::DataSourceEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("DataSourceEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::DataSourceEditor::ListSources() {
  std::error_code error;
  std::filesystem::recursive_directory_iterator files(
      std::filesystem::path(AssetFolder), error);
  for (const std::filesystem::directory_entry &file : files) {
    const std::string path = file.path().generic_string();
    if (file.is_regular_file() && path.ends_with(SourcesExtension)) {
      ListFileSources(path);
    }
  }
  ListCodeSources();
}

void zorynth::DataSourceEditor::ListFileSources(const std::string &path) {
  YamlDocument document;
  if (!document.TryLoad(path)) {
    ShowStatus(document.GetError());
    return;
  }
  const YamlNode root = document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    return;
  }
  for (int index = 0; index < root.GetCount(); index++) {
    if (!AddSource(root.GetKey(index).GetScalar(),
                   FindYamlTypeName(root.GetValue(index)), path)) {
      return;
    }
  }
}

void zorynth::DataSourceEditor::ListCodeSources() {
  for (int index = 0; index < DataSourceDeclaration::GetCount(); index++) {
    const DataSourceDeclaration &declaration =
        DataSourceDeclaration::Get(index);
    if (FindSource(declaration.GetName()) >= 0) {
      continue;
    }
    if (!AddSource(declaration.GetName(), FindCodeTypeName(declaration),
                   CodeOrigin)) {
      return;
    }
  }
}

bool zorynth::DataSourceEditor::AddSource(std::string_view name,
                                          std::string_view typeName,
                                          std::string_view origin) {
  if (m_sourceCount >= MaxSources || m_sourceList.Get().IsFull()) {
    ShowStatus("Trop de data sources : seules les " +
               std::to_string(MaxSources) + " premières sont listées");
    return false;
  }
  m_names[m_sourceCount] = name;
  m_typeNames[m_sourceCount] = typeName;
  m_origins[m_sourceCount] = origin;
  m_labels[m_sourceCount] =
      std::string(name) + " (" + std::string(origin) + ")";
  m_sourceList.Get().AddAsset(m_labels[m_sourceCount], *m_assets,
                              HandleOf<ZObject>(*this));
  m_sourceCount++;
  return true;
}

bool zorynth::DataSourceEditor::CheckNewSource(std::string_view name,
                                               std::string_view type,
                                               std::string_view file) {
  if (!DataSourceDeclaration::IsValidName(name)) {
    ShowStatus("Nom invalide : minuscules, chiffres, '_' et '.'");
    return false;
  }
  if (FindSource(name) >= 0) {
    ShowStatus("'" + std::string(name) + "' existe déjà");
    return false;
  }
  if (DataSourceValueType::Find(type) == nullptr) {
    ShowStatus("Type de valeur inconnu : '" + std::string(type) + "'");
    return false;
  }
  if (!file.starts_with(std::string(AssetFolder) + "/") ||
      !file.ends_with(SourcesExtension) || !IsCanonicalAssetPath(file)) {
    ShowStatus("Fichier invalide : un chemin assets/....sources.yaml");
    return false;
  }
  return true;
}

bool zorynth::DataSourceEditor::WriteNewSourcesFile(const std::string &file,
                                                    std::string_view name,
                                                    std::string_view type) {
  std::error_code error;
  std::filesystem::create_directories(std::filesystem::path(file).parent_path(),
                                      error);
  const std::string content = std::string(name) + ":\n  " +
                              std::string(TypeKey) + ": " + std::string(type) +
                              "\n";
  if (error || !WriteFile(file, content)) {
    ShowStatus("Création impossible : '" + file + "' non inscriptible");
    return false;
  }
  return true;
}

int zorynth::DataSourceEditor::FindSource(std::string_view name) const {
  for (int index = 0; index < m_sourceCount; index++) {
    if (!m_isRemoved[index] && m_names[index] == name) {
      return index;
    }
  }
  return -1;
}

void zorynth::DataSourceEditor::RequestSelect(int index) {
  RefreshModified();
  const bool isOtherFile =
      IsDeclaredInCode(index) || m_origins[index] != m_openedFile;
  if (m_isModified && isOtherFile && m_discardConfirmation != index) {
    m_discardConfirmation = index;
    ShowStatus("Modifications non sauvegardées : cliquez à nouveau pour les "
               "abandonner");
    return;
  }
  Select(index);
}

void zorynth::DataSourceEditor::Select(int index) {
  m_selected = index;
  m_discardConfirmation = -1;
  m_title.Get().SetString(m_names[index] + " : " + m_typeNames[index]);
  if (IsDeclaredInCode(index)) {
    m_inspector.Get().Clear();
    ShowStatus("Déclarée en C++ : lecture seule");
    return;
  }
  if (m_origins[index] != m_openedFile && !OpenFile(m_origins[index])) {
    return;
  }
  InspectSelected();
  ShowStatus("Déclarée dans " + m_origins[index]);
}

bool zorynth::DataSourceEditor::OpenFile(const std::string &path) {
  m_inspector.Get().Clear();
  if (!m_document.TryLoad(path)) {
    m_openedFile.clear();
    ShowStatus(m_document.GetError());
    return false;
  }
  if (path != m_openedFile) {
    m_history.Reset(m_document.Format());
  }
  m_openedFile = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  return true;
}

void zorynth::DataSourceEditor::InspectSelected() {
  m_inspector.Get().Clear();
  if (IsDeclaredInCode(m_selected)) {
    return;
  }
  const YamlNode root = m_document.GetRoot();
  const YamlNode description = root.IsValid() && root.IsMapping()
                                   ? root.Find(m_names[m_selected])
                                   : YamlNode{};
  if (!description.IsValid() || !description.IsMapping()) {
    ShowStatus("'" + m_names[m_selected] + "' n'est pas un mapping dans " +
               m_openedFile);
    return;
  }
  m_title.Get().SetString(m_names[m_selected] + " : " +
                          m_typeNames[m_selected]);
  if (description.Find(FilterKey).IsValid()) {
    m_inspector.Get().InspectKeys(m_document, description);
    return;
  }
  FieldNameCollector fields(*m_assets);
  std::string unused;
  fields.Field(TypeKey, unused);
  fields.Field(ValueKey, unused);
  m_inspector.Get().Inspect(m_document, description, fields);
}

void zorynth::DataSourceEditor::RefreshTypeNames() {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    return;
  }
  for (int index = 0; index < m_sourceCount; index++) {
    const YamlNode description = root.Find(m_names[index]);
    if (m_origins[index] == m_openedFile && description.IsValid()) {
      m_typeNames[index] = FindYamlTypeName(description);
    }
  }
}

void zorynth::DataSourceEditor::RefreshModified() {
  if (m_inspector.Get().ConsumeChange()) {
    m_isModified = true;
    ShowStatus("Modifié, non sauvegardé");
  }
}

void zorynth::DataSourceEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}

void zorynth::DataSourceEditor::SuggestValueTypes() {
  const Handle<UISuggestionList> suggestions =
      UISuggestionList::OpenWhileEditing(*this, m_newType);
  if (!suggestions.IsValid()) {
    return;
  }
  for (int index = 0; index < DataSourceValueType::GetCount(); index++) {
    suggestions.Get().AddSuggestion(DataSourceValueType::Get(index).GetName());
  }
}
