#include "editor/DataAssetEditor.h"
#include "assets/AssetKey.h"
#include "assets/EntityAsset.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "core/World.h"
#include "editor/EditorFiles.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIInspector.h"
#include "ui/UISplitter.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "ui/UIWorldView.h"
#include <cstdio>
#include <filesystem>
#include <system_error>

namespace {
REGISTER_UI_ELEMENT(DataAssetEditor);

constexpr std::string_view NoAssetTitle = "Aucun data asset ouvert";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view YamlExtension = ".yaml";
constexpr std::string_view BackupExtension = ".backup";
constexpr std::string_view ParticleExtension = ".particle.yaml";
constexpr sf::Time PreviewEmitInterval = sf::seconds(0.5f);
constexpr sf::Vector2f PreviewEmitDirection{0.f, -1.f};
constexpr float PreviewGap = 8.f;
constexpr std::string_view ExcludedFolders[] = {
    "assets/shaders/", "assets/entities/", "assets/scenes/",
    "assets/ui/",      "assets/screens/",  "assets/editor/"};

struct DataAssetType {
  std::string_view Name;
  std::string_view Extension;
  std::string_view Content;
};

constexpr DataAssetType DataAssetTypes[] = {
    {"animation", ".animation.yaml",
     "frame_size: [16, 16]\nframe_count: 1\nframe_duration: 0.1\nmode: loop\n"},
    {"camera_shake", ".camera_shake.yaml",
     "zoom: 0\namplitude: 0\nfrequency: 10\nduration: 0.1\n"},
    {"wave", ".wave.yaml",
     "groups: []\nstrategy: {type: BurstSpawnStrategy, radius: 200}\n"},
    {"particle", ".particle.yaml",
     "count: 8\nspeed: 100\nspread: 360\nlifetime: 0.5\ndrag: 0\nsize: 4\n"
     "color: [255, 255, 255]\nz_order: 0\n"},
    {"skill", ".skill.yaml",
     "name: \"\"\ndescription: \"\"\nkind: passive\nrequires: []\n"},
    {"skill_pool", ".skill_pool.yaml", "skills: []\n"},
    {"text_scroll", ".text_scroll.yaml",
     "direction: [1, 0]\nspeed: 30\nstart_pause: 1\nend_pause: 1\n"},
    {"sources", ".sources.yaml", "{}\n"},
};

constexpr int DataAssetTypeCount =
    static_cast<int>(sizeof(DataAssetTypes) / sizeof(DataAssetTypes[0]));

const DataAssetType *FindDataAssetType(std::string_view name) {
  for (int index = 0; index < DataAssetTypeCount; index++) {
    if (DataAssetTypes[index].Name == name) {
      return &DataAssetTypes[index];
    }
  }
  return nullptr;
}

std::string ListDataAssetTypeNames() {
  std::string names;
  for (int index = 0; index < DataAssetTypeCount; index++) {
    names += names.empty() ? "" : ", ";
    names += DataAssetTypes[index].Name;
  }
  return names;
}

constexpr int ExcludedFolderCount =
    static_cast<int>(sizeof(ExcludedFolders) / sizeof(ExcludedFolders[0]));

bool IsInExcludedFolder(std::string_view path) {
  for (int index = 0; index < ExcludedFolderCount; index++) {
    if (path.starts_with(ExcludedFolders[index])) {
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
  m_previewEffect.Reset();
  m_previewFrame.Get().SetVisible(false);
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
  if (path != m_openedPath) {
    m_history.Reset(m_document.Format());
  }
  m_openedPath = path;
  m_inspector.Get().ConsumeChange();
  m_isModified = false;
  m_discardConfirmationPath.clear();
  m_title.Get().SetString(m_openedPath);
  ShowStatus("");
  m_inspector.Get().InspectKeys(m_document, root);
  ShowParticlePreview();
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

bool zorynth::DataAssetEditor::CreateAsset(std::string_view path,
                                           std::string_view type) {
  const DataAssetType *assetType = FindDataAssetType(type);
  if (assetType == nullptr) {
    ShowStatus("Type inconnu '" + std::string(type) +
               "', types possibles : " + ListDataAssetTypeNames());
    return false;
  }
  const std::string fullPath = std::string(AssetFolder) + "/" +
                               std::string(path) +
                               std::string(assetType->Extension);
  if (path.empty() || !IsCanonicalAssetPath(fullPath) ||
      IsInExcludedFolder(fullPath)) {
    ShowStatus("Chemin invalide : relatif à assets/, minuscules, chiffres, "
               "_ - et /, hors dossiers réservés");
    return false;
  }
  std::error_code error;
  if (std::filesystem::exists(fullPath, error)) {
    ShowStatus("'" + fullPath + "' existe déjà");
    return false;
  }
  std::filesystem::create_directories(
      std::filesystem::path(fullPath).parent_path(), error);
  if (error || !WriteFile(fullPath, std::string(assetType->Content))) {
    ShowStatus("Création impossible : '" + fullPath + "' non inscriptible");
    return false;
  }
  if (!ListAsset(fullPath)) {
    return false;
  }
  m_search.Get().SetString("");
  RequestOpen(fullPath);
  if (IsOpen() && m_openedPath == fullPath) {
    ShowStatus("Créé : " + fullPath);
  }
  return true;
}

void zorynth::DataAssetEditor::ShowParticlePreview() {
  if (!m_openedPath.ends_with(ParticleExtension)) {
    return;
  }
  AssetKey<ParticleEffectAsset> key =
      m_assets->FindByPath<ParticleEffectAsset>(m_openedPath).GetKey();
  if (key.IsNull()) {
    key = m_assets->RegisterFile<ParticleEffectAsset>(m_openedPath).GetKey();
  }
  m_previewEffect = m_assets->Reload(key);
  m_preview.Get().ShowEntity({});
  m_previewFrame.Get().SetVisible(true);
  m_previewEmitClock.restart();
}

void zorynth::DataAssetEditor::EmitPreviewParticles() {
  if (!m_previewEffect.IsValid() ||
      !m_previewFrame.Get().IsVisibleInHierarchy() ||
      m_previewEmitClock.getElapsedTime() < PreviewEmitInterval) {
    return;
  }
  m_previewEmitClock.restart();
  m_preview.Get().GetWorld().GetParticles().Emit(m_previewEffect, {},
                                                 PreviewEmitDirection);
}

void zorynth::DataAssetEditor::FitInspectorBesidePreview() {
  if (!m_previewFrame.Get().IsVisible()) {
    return;
  }
  const float previewWidth = m_previewFrame.Get().GetSize().x + PreviewGap;
  m_inspector.Get().SetSize(m_inspector.Get().GetSize() -
                            sf::Vector2f(previewWidth, 0.f));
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
  if (&button == &m_newButton.Get()) {
    CreateAsset(m_newPath.Get().GetTypedString(),
                m_newType.Get().GetTypedString());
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
  m_previewFrame = FindPart<UIElement>("preview_frame");
  m_previewFrame.Get().SetVisible(false);
  m_preview = FindPart<UIWorldView>("preview");
  m_saveButton = FindPart<UIButton>("save");
  m_saveButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_newPath = FindPart<UITextField>("new_path");
  m_newType = FindPart<UITextField>("new_type");
  m_newButton = FindPart<UIButton>("new_asset");
  m_newButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assets = &context.Assets;
  m_title.Get().SetString(NoAssetTitle);
  ListAssets();
  SetupSplitLayout();
}

void zorynth::DataAssetEditor::SetupSplitLayout() {
  m_splitLayout.SetSplitters(FindPart<UISplitter>("sidebar_splitter"), {}, {});
  m_splitLayout.AddPart(FindPart<UIElement>("sidebar"),
                        EditorSplitLayout::Role::Sidebar);
  m_splitLayout.AddPart(m_title, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_status, EditorSplitLayout::Role::BesideSidebar);
  m_splitLayout.AddPart(m_inspector, EditorSplitLayout::Role::BesideSidebar);
}

void zorynth::DataAssetEditor::HandleShortcuts(const action::UI &actions) {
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

void zorynth::DataAssetEditor::RecordHistory(const action::UI &actions) {
  const bool isEditing =
      actions.Click.GetValue() || HasDescendantCapturingKeyboard();
  if (IsOpen() && IsVisibleInHierarchy() && !isEditing) {
    m_history.Record(m_document.Format());
  }
}

bool zorynth::DataAssetEditor::UndoChange() {
  std::string text;
  if (!m_history.Undo(text)) {
    ShowStatus("Rien à annuler");
    return false;
  }
  RestoreText(text);
  ShowStatus("Annulé, non sauvegardé");
  return true;
}

bool zorynth::DataAssetEditor::RedoChange() {
  std::string text;
  if (!m_history.Redo(text)) {
    ShowStatus("Rien à rétablir");
    return false;
  }
  RestoreText(text);
  ShowStatus("Rétabli, non sauvegardé");
  return true;
}

void zorynth::DataAssetEditor::RestoreText(const std::string &text) {
  m_inspector.Get().Clear();
  if (!m_document.TryLoadText(text)) {
    ShowStatus(m_document.GetError());
    return;
  }
  const YamlNode root = m_document.GetRoot();
  if (root.IsValid() && root.IsMapping()) {
    m_inspector.Get().InspectKeys(m_document, root);
  }
  m_isModified = true;
}

void zorynth::DataAssetEditor::OnUpdate(const GameContext &context) {
  const action::UI &actions = context.Input.GetUIActionMap();
  if (IsVisibleInHierarchy()) {
    HandleShortcuts(actions);
  }
  m_splitLayout.Apply(GetRect().size.x,
                      EditorSplitLayout::DefaultMinCenterWidth);
  FitInspectorBesidePreview();
  EmitPreviewParticles();
  m_assetList.Get().Filter(m_search.Get().GetTypedString());
  RefreshModified();
  RecordHistory(actions);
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
