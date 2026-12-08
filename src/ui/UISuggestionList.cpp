#include "ui/UISuggestionList.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/TextSearch.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIScrollView.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"

namespace {
REGISTER_UI_ELEMENT(UISuggestionList);
} // namespace

zorynth::UISuggestionList::UISuggestionList() {
  SetBackgroundColor(DefaultBackgroundColor);
  SetVisible(false);
}

zorynth::Handle<zorynth::UISuggestionList>
zorynth::UISuggestionList::FindFrom(UIElement &element) {
  UIElement *ancestor = &element;
  while (ancestor->GetParent().IsValid()) {
    ancestor = &ancestor->GetParent().Get();
    const Handle<UISuggestionList> found =
        ancestor->FindChild<UISuggestionList>(ElementName);
    if (found.IsValid()) {
      return found;
    }
  }
  return {};
}

zorynth::Handle<zorynth::UISuggestionList>
zorynth::UISuggestionList::OpenWhileEditing(UIElement &element,
                                            Handle<UITextField> field) {
  if (!field.IsValid() || !field.Get().IsEditing()) {
    return {};
  }
  const Handle<UISuggestionList> suggestions = FindFrom(element);
  if (!suggestions.IsValid() || suggestions.Get().IsOpenFor(field.Get())) {
    return {};
  }
  suggestions.Get().Open(field);
  return suggestions;
}

void zorynth::UISuggestionList::Describe(FieldVisitor &visitor) {
  UIPanel::Describe(visitor);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UISuggestionList::Describe: character size must be positive");
  }
  m_characterSize = static_cast<unsigned>(characterSize);
  visitor.Field("row_height", m_rowHeight);
  if (m_rowHeight <= 0.f) {
    Fatal("UISuggestionList::Describe: row height must be positive");
  }
}

void zorynth::UISuggestionList::Open(Handle<UITextField> field) {
  if (!field.IsValid()) {
    Fatal("UISuggestionList::Open: invalid field");
  }
  Close();
  m_field = field;
  m_openedText = field.Get().GetTypedString();
}

void zorynth::UISuggestionList::AddSuggestion(std::string_view text) {
  if (!m_field.IsValid()) {
    Fatal("UISuggestionList::AddSuggestion: list is not open");
  }
  if (m_count >= MaxSuggestions) {
    return;
  }
  const Handle<UIButton> button = m_list.Get().AddChild<UIButton>();
  button.Get().SetSize({0.f, m_rowHeight});
  button.Get().Subscribe(HandleOf<ZObject>(*this));
  const Handle<UIText> label = button.Get().AddChild<UIText>();
  label.Get().SetFont(m_font);
  label.Get().SetCharacterSize(m_characterSize);
  label.Get().SetAlignment({0.f, 0.5f});
  label.Get().SetPosition({6.f, 0.f});
  label.Get().SetString(text);
  m_buttons[m_count] = button;
  m_suggestions[m_count] = text;
  m_count++;
  m_appliedFilter.clear();
  m_shownCount = -1;
}

void zorynth::UISuggestionList::Close() {
  for (int index = 0; index < m_count; index++) {
    m_list.Get().RemoveChild(m_buttons[index].Cast<UIElement>());
    m_buttons[index].Reset();
  }
  m_count = 0;
  m_shownCount = 0;
  m_appliedFilter.clear();
  m_field.Reset();
  SetVisible(false);
}

bool zorynth::UISuggestionList::IsOpenFor(const UITextField &field) const {
  return m_field.IsValid() && &m_field.Get() == &field;
}

bool zorynth::UISuggestionList::ConsumePick(const UITextField &field) {
  if (!m_pickedField.IsValid() || &m_pickedField.Get() != &field) {
    return false;
  }
  m_pickedField.Reset();
  return true;
}

void zorynth::UISuggestionList::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_count; index++) {
    if (&m_buttons[index].Get() == &button && m_field.IsValid()) {
      m_field.Get().SetString(m_suggestions[index]);
      m_pickedField = m_field;
      Close();
      return;
    }
  }
}

void zorynth::UISuggestionList::OnInitialize(const GameContext &context) {
  UIPanel::OnInitialize(context);
  m_list = AddChild<UIScrollView>();
  m_list.Get().SetAnchors({0.f, 0.f}, {1.f, 1.f});
}

void zorynth::UISuggestionList::OnUpdate(const GameContext &context) {
  UIPanel::OnUpdate(context);
  if (!m_field.IsValid()) {
    return;
  }
  if (!m_field.Get().IsEditing()) {
    Close();
    return;
  }
  ApplyFilter(FindFilter());
  SetVisible(m_shownCount > 0);
  PlaceUnderField();
}

void zorynth::UISuggestionList::ApplyFilter(std::string_view filter) {
  if (m_shownCount >= 0 && filter == m_appliedFilter) {
    return;
  }
  m_appliedFilter = filter;
  m_shownCount = 0;
  for (int index = 0; index < m_count; index++) {
    const bool isShown = ContainsIgnoringCase(m_suggestions[index], filter);
    m_buttons[index].Get().SetVisible(isShown);
    if (isShown) {
      m_shownCount++;
    }
  }
}

std::string zorynth::UISuggestionList::FindFilter() const {
  const std::string typed = m_field.Get().GetTypedString();
  return typed == m_openedText ? std::string() : typed;
}

void zorynth::UISuggestionList::PlaceUnderField() {
  const sf::FloatRect fieldRect = m_field.Get().GetRect();
  sf::Vector2f origin;
  if (GetParent().IsValid()) {
    origin = GetParent().Get().GetRect().position;
  }
  const int rowCount =
      m_shownCount < MaxVisibleRows ? m_shownCount : MaxVisibleRows;
  SetAnchors({0.f, 0.f}, {0.f, 0.f});
  SetPivot({0.f, 0.f});
  SetPosition(fieldRect.position - origin +
              sf::Vector2f(0.f, fieldRect.size.y));
  SetSize({fieldRect.size.x, m_rowHeight * static_cast<float>(rowCount)});
}
