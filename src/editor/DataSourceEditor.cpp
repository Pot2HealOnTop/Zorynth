#include "editor/DataSourceEditor.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <filesystem>
#include <system_error>

namespace {
REGISTER_UI_ELEMENT(DataSourceEditor);

constexpr std::string_view NoSourceTitle = "Aucune data source sélectionnée";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view SourcesExtension = ".sources.yaml";
constexpr std::string_view TypeKey = "type";
constexpr std::string_view FilterKey = "filter";
constexpr std::string_view FilteredTypeName = "filtre";
constexpr std::string_view UnknownTypeName = "?";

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

void zorynth::DataSourceEditor::OnButtonPressed(UIButton &button) {
  const std::string_view label = m_sourceList.Get().FindPath(button);
  for (int index = 0; index < m_sourceCount; index++) {
    if (label.data() == m_labels[index].data()) {
      Select(index);
      return;
    }
  }
}

void zorynth::DataSourceEditor::OnInitialize(const GameContext &context) {
  m_sourceList = FindPart<EditorAssetList>("source_list");
  m_search = FindPart<UITextField>("search");
  m_title = FindPart<UIText>("title");
  m_status = FindPart<UIText>("status");
  m_assets = &context.Assets;
  m_title.Get().SetString(NoSourceTitle);
  ListSources();
}

void zorynth::DataSourceEditor::OnUpdate(const GameContext &) {
  m_sourceList.Get().Filter(m_search.Get().GetTypedString());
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
  m_labels[m_sourceCount] = std::string(name) + " : " + std::string(typeName) +
                            " (" + std::string(origin) + ")";
  m_sourceList.Get().AddAsset(m_labels[m_sourceCount], *m_assets,
                              HandleOf<ZObject>(*this));
  m_sourceCount++;
  return true;
}

int zorynth::DataSourceEditor::FindSource(std::string_view name) const {
  for (int index = 0; index < m_sourceCount; index++) {
    if (m_names[index] == name) {
      return index;
    }
  }
  return -1;
}

void zorynth::DataSourceEditor::Select(int index) {
  m_selected = index;
  m_title.Get().SetString(m_names[index] + " : " + m_typeNames[index]);
  if (IsDeclaredInCode(index)) {
    ShowStatus("Déclarée en C++ : lecture seule");
    return;
  }
  ShowStatus("Déclarée dans " + m_origins[index]);
}

void zorynth::DataSourceEditor::ShowStatus(std::string_view message) {
  m_status.Get().SetString(message);
}
