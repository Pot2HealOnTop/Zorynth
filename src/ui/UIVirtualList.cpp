#include "ui/UIVirtualList.h"
#include "core/Fatal.h"
#include "core/TextSearch.h"
#include "ui/UIButton.h"
#include "ui/UIContainer.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"

namespace {
REGISTER_UI_ELEMENT(UIVirtualList);
} // namespace

void zorynth::UIVirtualList::SetRowHeight(float rowHeight) {
  if (rowHeight <= 0.f) {
    Fatal("UIVirtualList::SetRowHeight: row height must be positive");
  }
  m_rowHeight = rowHeight;
  for (int row = 0; row < m_rowCount; row++) {
    m_rows[row].Get().SetSize({0.f, m_rowHeight});
  }
}

void zorynth::UIVirtualList::AddItem(std::string_view text) {
  if (IsFull()) {
    Fatal("UIVirtualList::AddItem: capacity exceeded");
  }
  m_items[m_itemCount] = text;
  m_itemCount++;
  CollectMatchingItems();
}

void zorynth::UIVirtualList::RemoveItem(std::string_view text) {
  for (int index = 0; index < m_itemCount; index++) {
    if (m_items[index].data() != text.data()) {
      continue;
    }
    for (int next = index + 1; next < m_itemCount; next++) {
      m_items[next - 1] = m_items[next];
    }
    m_itemCount--;
    m_items[m_itemCount] = {};
    if (m_rowCount > m_itemCount) {
      RemoveLastRow();
    }
    CollectMatchingItems();
    return;
  }
  Fatal("UIVirtualList::RemoveItem: unknown item");
}

void zorynth::UIVirtualList::ClearItems() {
  for (int index = 0; index < m_itemCount; index++) {
    m_items[index] = {};
  }
  m_itemCount = 0;
  m_appliedFilter.clear();
  CollectMatchingItems();
  ScrollTo(0.f);
}

void zorynth::UIVirtualList::Filter(std::string_view filter) {
  if (filter == m_appliedFilter) {
    return;
  }
  m_appliedFilter = filter;
  CollectMatchingItems();
}

std::string_view zorynth::UIVirtualList::GetItem(int index) const {
  if (index < 0 || index >= m_itemCount) {
    Fatal("UIVirtualList::GetItem: index out of range");
  }
  return m_items[index];
}

int zorynth::UIVirtualList::FindItem(const UIButton &button) const {
  for (int row = 0; row < m_rowCount; row++) {
    if (&m_rows[row].Get() == &button && m_rowItems[row] >= 0) {
      return m_rowItems[row];
    }
  }
  return NoItem;
}

bool zorynth::UIVirtualList::NeedsRow() const {
  return m_rowCount < m_itemCount && m_rowCount < MaxRows;
}

zorynth::UIElement &zorynth::UIVirtualList::GetNextRowParent() {
  if (m_rowCount >= MaxRows) {
    Fatal("UIVirtualList::GetNextRowParent: row capacity exceeded");
  }
  if (!m_topSpacer.IsValid()) {
    CreateRowStructure();
  }
  return m_rowGroups[m_rowCount / RowsPerGroup].Get();
}

void zorynth::UIVirtualList::AddRow(Handle<UIButton> row) {
  if (!row.IsValid() || &row.Get().GetParent().Get() != &GetNextRowParent()) {
    Fatal("UIVirtualList::AddRow: row must be a child of GetNextRowParent");
  }
  row.Get().SetSize({0.f, m_rowHeight});
  row.Get().SetVisible(false);
  m_rows[m_rowCount] = row;
  m_rowItems[m_rowCount] = Unbound;
  m_rowCount++;
}

void zorynth::UIVirtualList::PrepareScrolledChildren() {
  if (!m_topSpacer.IsValid()) {
    return;
  }
  const int shownRowCount = CountShownRows();
  const int firstMatch = ComputeFirstShownMatch(shownRowCount);
  for (int row = 0; row < m_rowCount; row++) {
    const bool isShown = row < shownRowCount;
    BindRow(row, isShown ? m_matchingItems[firstMatch + row] : NoItem);
  }
  SizeRowGroups(shownRowCount);
  SizeSpacer(m_topSpacer.Get(), firstMatch);
  SizeSpacer(m_bottomSpacer.Get(),
             m_matchingCount - firstMatch - shownRowCount);
}

void zorynth::UIVirtualList::CreateRowStructure() {
  m_topSpacer = AddChild<UIElement>();
  for (int group = 0; group < MaxRowGroups; group++) {
    m_rowGroups[group] = AddChild<VerticalContainer>();
    m_rowGroups[group].Get().SetSpacing(GetSpacing());
  }
  m_bottomSpacer = AddChild<UIElement>();
}

void zorynth::UIVirtualList::RemoveLastRow() {
  m_rowCount--;
  UIElement &group = m_rowGroups[m_rowCount / RowsPerGroup].Get();
  group.RemoveChild(m_rows[m_rowCount].Cast<UIElement>());
  m_rows[m_rowCount].Reset();
}

void zorynth::UIVirtualList::CollectMatchingItems() {
  m_matchingCount = 0;
  for (int index = 0; index < m_itemCount; index++) {
    if (ContainsIgnoringCase(m_items[index], m_appliedFilter)) {
      m_matchingItems[m_matchingCount] = index;
      m_matchingCount++;
    }
  }
  UnbindRows();
}

void zorynth::UIVirtualList::UnbindRows() {
  for (int row = 0; row < m_rowCount; row++) {
    m_rowItems[row] = Unbound;
  }
}

int zorynth::UIVirtualList::CountShownRows() const {
  const int fittingRowCount =
      static_cast<int>(GetRect().size.y / GetRowPitch()) + 2;
  int shownRowCount =
      fittingRowCount < m_rowCount ? fittingRowCount : m_rowCount;
  if (shownRowCount > m_matchingCount) {
    shownRowCount = m_matchingCount;
  }
  return shownRowCount;
}

int zorynth::UIVirtualList::ComputeFirstShownMatch(int shownRowCount) const {
  const int lastFirstMatch = m_matchingCount - shownRowCount;
  const int scrolledMatch =
      static_cast<int>((GetScroll() - GetPadding()) / GetRowPitch());
  if (scrolledMatch < 0) {
    return 0;
  }
  return scrolledMatch < lastFirstMatch ? scrolledMatch : lastFirstMatch;
}

void zorynth::UIVirtualList::BindRow(int row, int item) {
  if (m_rowItems[row] == item) {
    return;
  }
  m_rowItems[row] = item;
  UIButton &button = m_rows[row].Get();
  button.SetVisible(item != NoItem);
  if (item != NoItem) {
    button.FindChild<UIText>(RowLabelName).Get().SetString(m_items[item]);
  }
}

void zorynth::UIVirtualList::SizeRowGroups(int shownRowCount) {
  for (int group = 0; group < MaxRowGroups; group++) {
    int groupRowCount = shownRowCount - group * RowsPerGroup;
    groupRowCount = groupRowCount < 0 ? 0 : groupRowCount;
    groupRowCount = groupRowCount < RowsPerGroup ? groupRowCount : RowsPerGroup;
    SizeSpacer(m_rowGroups[group].Get(), groupRowCount);
  }
}

void zorynth::UIVirtualList::SizeSpacer(UIElement &spacer, int rowCount) const {
  spacer.SetVisible(rowCount > 0);
  spacer.SetSize({0.f, MeasureRows(rowCount)});
}

float zorynth::UIVirtualList::MeasureRows(int rowCount) const {
  if (rowCount <= 0) {
    return 0.f;
  }
  return static_cast<float>(rowCount) * GetRowPitch() - GetSpacing();
}
