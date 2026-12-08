#ifndef __UI_SUGGESTION_LIST
#define __UI_SUGGESTION_LIST

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIPanel.h"
#include <string>
#include <string_view>

namespace zorynth {
class UIButton;
class UIScrollView;
class UITextField;

class UISuggestionList : public UIPanel, public IUIButtonListener {
public:
  static constexpr int MaxSuggestions = static_cast<int>(MaxChildren);
  static constexpr int MaxVisibleRows = 10;
  static constexpr float DefaultRowHeight = 24.f;
  static constexpr unsigned DefaultCharacterSize = 14;
  static constexpr std::string_view ElementName = "suggestions";
  static constexpr sf::Color DefaultBackgroundColor{15, 15, 20};

  UISuggestionList();

  static Handle<UISuggestionList> FindFrom(UIElement &element);
  static Handle<UISuggestionList> OpenWhileEditing(UIElement &element,
                                                   Handle<UITextField> field);

  void Describe(FieldVisitor &visitor) override;

  void Open(Handle<UITextField> field);
  void AddSuggestion(std::string_view text);
  void Close();
  bool IsOpenFor(const UITextField &field) const;
  bool ConsumePick(const UITextField &field);
  int GetSuggestionCount() const { return m_count; }
  int GetShownCount() const { return m_shownCount; }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  void ApplyFilter(std::string_view filter);
  std::string FindFilter() const;
  void PlaceUnderField();

  Handle<UIScrollView> m_list;
  Handle<UITextField> m_field;
  Handle<UITextField> m_pickedField;
  Handle<UIButton> m_buttons[MaxSuggestions]{};
  std::string m_suggestions[MaxSuggestions];
  int m_count = 0;
  int m_shownCount = 0;
  std::string m_appliedFilter;
  std::string m_openedText;
  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_rowHeight = DefaultRowHeight;
};
} // namespace zorynth

#endif // __UI_SUGGESTION_LIST
