#include "ui/UITabView.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"
#include <cstddef>

namespace {
REGISTER_UI_ELEMENT(UITabView);
} // namespace

void zorynth::UITabView::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UITabView::Describe: character size must be positive");
  }
  m_characterSize = static_cast<unsigned>(characterSize);
  visitor.Field("tab_height", m_tabHeight);
  if (m_tabHeight <= 0.f) {
    Fatal("UITabView::Describe: tab height must be positive");
  }
  visitor.Field("tab_width", m_tabWidth);
  if (m_tabWidth <= 0.f) {
    Fatal("UITabView::Describe: tab width must be positive");
  }
}

void zorynth::UITabView::Select(int page) {
  if (page < 0 || page >= m_pageCount) {
    Fatal("UITabView::Select: page out of range");
  }
  m_selected = page;
  for (int index = 0; index < m_pageCount; index++) {
    const bool isSelected = index == m_selected;
    GetChild(static_cast<std::size_t>(index)).Get().SetVisible(isSelected);
    m_tabs[index].Get().SetNormalColor(
        isSelected ? SelectedTabColor : UIButton::DefaultNormalColor);
  }
}

void zorynth::UITabView::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_pageCount; index++) {
    if (&m_tabs[index].Get() == &button) {
      Select(index);
      return;
    }
  }
}

void zorynth::UITabView::OnInitialize(const GameContext &) {
  m_pageCount = static_cast<int>(GetChildCount());
  if (m_pageCount == 0) {
    Fatal("UITabView::OnInitialize: expected at least one page");
  }
  if (m_pageCount > MaxPages) {
    Fatal("UITabView::OnInitialize: too many pages");
  }
  if (!m_font.IsValid()) {
    Fatal("UITabView::OnInitialize: font is not set");
  }
  for (int index = 0; index < m_pageCount; index++) {
    AddTab(index);
  }
  Select(0);
}

void zorynth::UITabView::AddTab(int page) {
  const Handle<UIButton> tab = AddChild<UIButton>();
  tab.Get().Subscribe(HandleOf<ZObject>(*this));
  const Handle<UIText> label = tab.Get().AddChild<UIText>();
  label.Get().SetFont(m_font);
  label.Get().SetCharacterSize(m_characterSize);
  label.Get().SetAlignment({0.5f, 0.5f});
  label.Get().SetString(
      GetChild(static_cast<std::size_t>(page)).Get().GetName());
  m_tabs[page] = tab;
}

void zorynth::UITabView::LayoutChildren() {
  const sf::FloatRect rect = GetRect();
  const sf::FloatRect pageRect({rect.position.x, rect.position.y + m_tabHeight},
                               {rect.size.x, rect.size.y - m_tabHeight});
  for (int index = 0; index < m_pageCount; index++) {
    const std::size_t pageIndex = static_cast<std::size_t>(index);
    PlaceChild(pageIndex, pageRect);
    const sf::FloatRect tabRect(
        {rect.position.x + static_cast<float>(index) * m_tabWidth,
         rect.position.y},
        {m_tabWidth, m_tabHeight});
    PlaceChild(static_cast<std::size_t>(m_pageCount + index), tabRect);
  }
}
