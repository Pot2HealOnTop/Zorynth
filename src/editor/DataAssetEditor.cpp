#include "editor/DataAssetEditor.h"
#include "core/GameContext.h"
#include "editor/EditorFiles.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include <cstdio>
#include <filesystem>
#include <system_error>

namespace {
REGISTER_UI_ELEMENT(DataAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucun data asset ouvert";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view YamlExtension = ".yaml";
constexpr std::string_view BackupExtension = ".backup";
constexpr std::string_view ExcludedFolders[] = {
    "assets/shaders/", "assets/entities/", "assets/scenes/",
    "assets/ui/",      "assets/screens/",  "assets/editor/"};

bool IsInExcludedFolder(std::string_view path) {
  for (const std::string_view folder : ExcludedFolders) {
    if (path.starts_with(folder)) {
      return true;
    }
  }
  return false;
}

bool IsDataAssetPath(std::string_view path) {
  return path.ends_with(YamlExtension) && !IsInExcludedFolder(path);
}
} // namespace

bool zorynth::DataAssetEditor::Open(std::string_view path) {
  m_inspector.Get().Clear();
  if (!m_document.TryLoad(path)) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus(m_document.GetError());
    return false;
  }
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid() || !root.IsMapping()) {
    m_openedPath.clear();
    m_title.Get().SetString(NoAssetTitle);
    ShowStatus("La racine de '" + std::string(path) + "' n'est pas un mapping");
    return false;
  }
  m_openedPath = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  m_discardConfirmationPath.clear();
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  m_inspector.Get().InspectKeys(m_document, root);
  return true;
}

bool zorynth::DataAssetEditor::Save() {
  RefreshModified();
  if (!IsOpen()) {
    ShowStatus("Aucun data asset ouvert à sauvegarder");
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
    ShowStatus("Sauvegarde annulée, data asset invalide : " + error);
    return false;
  }
  Reopen();
  ShowStatus("Sauvegardé");
  return true;
}

void zorynth::DataAssetEditor::Reopen() {
  const std::string path = m_openedPath;
  Open(path);
}

void zorynth::DataAssetEditor::OnButtonPressed(UIButton &button) {
  if (&button == &m_saveButton.Get()) {
    Save();
    return;
  }
  const std::string_view path = m_assetList.Get().FindPath(button);
  if (!path.empty()) {
    RequestOpen(path);
  }
}

void zorynth::DataAssetEditor::OnFatal() {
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

void zorynth::DataAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<EditorAssetList>("asset_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_inspector = FindPart<UIInspector>("inspector");
  m_saveButton = FindPart<UIButton>("save");
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
  m_title.Get().SetString(NoAssetTitle);
  ListAssets();
}

void zorynth::DataAssetEditor::OnUpdate(const GameContext &) {
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
  RefreshModified();
}

template <typename T>
zorynth::Handle<T> zorynth::DataAssetEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("DataAssetEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::DataAssetEditor::ListAssets() {
  std::error_code error;
  std::filesystem::recursive_directory_iterator files(
      std::filesystem::path(AssetFolder), error);
  for (const std::filesystem::directory_entry &file : files) {
    const std::string path = file.path().generic_string();
    if (file.is_regular_file() && IsDataAssetPath(path) && !ListAsset(path)) {
      return;
    }
  }
}

bool zorynth::DataAssetEditor::ListAsset(const std::string &path) {
  if (m_pathCount >= MaxAssets || m_assetList.Get().IsFull()) {
    ShowStatus("Trop de data assets : seuls les " + std::to_string(MaxAssets) +
               " premiers sont listés");
    return false;
  }
  m_paths[m_pathCount] = path;
  m_assetList.Get().AddAsset(m_paths[m_pathCount], *m_assets,
                             HandleOf<ZObject>(*this));
  m_pathCount++;
  return true;
}

void zorynth::DataAssetEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}

void zorynth::DataAssetEditor::RefreshModified() {
  if (m_inspector.Get().ConsumeChange()) {
    m_isModified = true;
    ShowStatus("Modifié, non sauvegardé");
  }
}

void zorynth::DataAssetEditor::RequestOpen(std::string_view path) {
  RefreshModified();
  if (m_isModified && m_discardConfirmationPath != path) {
    m_discardConfirmationPath = path;
    ShowStatus("Modifications non sauvegardées : cliquez à nouveau pour les "
               "abandonner");
    return;
  }
  Open(path);
}
