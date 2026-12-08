#ifndef __DATA_SOURCE_EDITOR
#define __DATA_SOURCE_EDITOR

#include "core/Fatal.h"
#include "core/Handle.h"
#include "editor/EditorAssetList.h"
#include "editor/EditorHistory.h"
#include "editor/EditorSplitLayout.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include <string>
#include <string_view>

namespace zorynth {
namespace action {
class UI;
}
class UIInspector;
class UIText;
class UITextField;

class DataSourceEditor : public UIElement,
                         public IUIButtonListener,
                         public FatalListener {
public:
  static constexpr int MaxSources = EditorAssetList::MaxAssets;
  static constexpr std::string_view CodeOrigin = "C++";

  int GetSourceCount() const { return m_sourceCount; }
  int GetSelected() const { return m_selected; }
  bool IsDeclaredInCode(int index) const;
  bool Save();
  bool DeleteSelected();
  bool CreateSource(std::string_view name, std::string_view type,
                    std::string_view file);
  bool IsModified() const { return m_isModified; }

  void OnButtonPressed(UIButton &button) override;
  void OnFatal() override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  void HandleShortcuts(const action::UI &actions);
  void RecordHistory(const action::UI &actions);
  bool UndoChange();
  bool RedoChange();
  void RestoreText(const std::string &text);
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListSources();
  void ListFileSources(const std::string &path);
  void ListCodeSources();
  bool AddSource(std::string_view name, std::string_view typeName,
                 std::string_view origin);
  int FindSource(std::string_view name) const;
  bool CheckNewSource(std::string_view name, std::string_view type,
                      std::string_view file);
  bool WriteNewSourcesFile(const std::string &file, std::string_view name,
                           std::string_view type);
  void Select(int index);
  void RequestSelect(int index);
  bool OpenFile(const std::string &path);
  void InspectSelected();
  void RefreshTypeNames();
  void RefreshModified();
  void ShowStatus(std::string_view message);
  void SetupSplitLayout();
  void SuggestValueTypes();

  Handle<EditorAssetList> m_sourceList;
  Handle<UITextField> m_search;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UIInspector> m_inspector;
  EditorSplitLayout m_splitLayout;
  Handle<UIButton> m_saveButton;
  Handle<UITextField> m_newName;
  Handle<UITextField> m_newType;
  Handle<UITextField> m_newFile;
  Handle<UIButton> m_newButton;
  Handle<UIButton> m_deleteButton;
  AssetManager *m_assets = nullptr;
  std::string m_names[MaxSources];
  std::string m_typeNames[MaxSources];
  std::string m_origins[MaxSources];
  std::string m_labels[MaxSources];
  bool m_isRemoved[MaxSources]{};
  int m_sourceCount = 0;
  int m_selected = -1;
  YamlDocument m_document;
  EditorHistory m_history;
  std::string m_openedFile;
  bool m_isModified = false;
  int m_discardConfirmation = -1;
};
} // namespace zorynth

#endif // __DATA_SOURCE_EDITOR
