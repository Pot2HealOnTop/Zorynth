#ifndef __DATA_SOURCE_EDITOR
#define __DATA_SOURCE_EDITOR

#include "core/Handle.h"
#include "editor/EditorAssetList.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include <string>
#include <string_view>

namespace zorynth {
class UIText;
class UITextField;

class DataSourceEditor : public UIElement, public IUIButtonListener {
public:
  static constexpr int MaxSources = EditorAssetList::MaxAssets;
  static constexpr std::string_view CodeOrigin = "C++";

  int GetSourceCount() const { return m_sourceCount; }
  int GetSelected() const { return m_selected; }
  bool IsDeclaredInCode(int index) const;

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListSources();
  void ListFileSources(const std::string &path);
  void ListCodeSources();
  bool AddSource(std::string_view name, std::string_view typeName,
                 std::string_view origin);
  int FindSource(std::string_view name) const;
  void Select(int index);
  void ShowStatus(std::string_view message);

  Handle<EditorAssetList> m_sourceList;
  Handle<UITextField> m_search;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  AssetManager *m_assets = nullptr;
  std::string m_names[MaxSources];
  std::string m_typeNames[MaxSources];
  std::string m_origins[MaxSources];
  std::string m_labels[MaxSources];
  int m_sourceCount = 0;
  int m_selected = -1;
};
} // namespace zorynth

#endif // __DATA_SOURCE_EDITOR
