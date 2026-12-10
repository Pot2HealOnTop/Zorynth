#ifndef __UI_VIRTUAL_LIST
#define __UI_VIRTUAL_LIST

#include "core/Handle.h"
#include "ui/UIScrollView.h"
#include <string>
#include <string_view>

namespace zorynth {
class UIButton;
class VerticalContainer;

class UIVirtualList : public UIScrollView {
public:
  static constexpr int MaxItems = 512;
  static constexpr int RowsPerGroup = static_cast<int>(MaxChildren);
  static constexpr int MaxRowGroups = 2;
  static constexpr int MaxRows = RowsPerGroup * MaxRowGroups;
  static constexpr int NoItem = -1;
  static constexpr float DefaultRowHeight = 28.f;
  static constexpr std::string_view RowLabelName = "label";

  void SetRowHeight(float rowHeight);
  float GetRowHeight() const { return m_rowHeight; }

  void AddItem(std::string_view text);
  void RemoveItem(std::string_view text);
  void ClearItems();
  void Filter(std::string_view filter);
  bool IsFull() const { return m_itemCount >= MaxItems; }
  int GetItemCount() const { return m_itemCount; }
  int GetMatchingCount() const { return m_matchingCount; }
  std::string_view GetItem(int index) const;
  int FindItem(const UIButton &button) const;

  bool NeedsRow() const;
  UIElement &GetNextRowParent();
  void AddRow(Handle<UIButton> row);

protected:
  void PrepareScrolledChildren() override;

private:
  static constexpr int Unbound = -2;

  void CreateRowStructure();
  void RemoveLastRow();
  void CollectMatchingItems();
  void UnbindRows();
  int CountShownRows() const;
  int ComputeFirstShownMatch(int shownRowCount) const;
  void BindRow(int row, int item);
  void SizeRowGroups(int shownRowCount);
  void SizeSpacer(UIElement &spacer, int rowCount) const;
  float MeasureRows(int rowCount) const;
  float GetRowPitch() const { return m_rowHeight + GetSpacing(); }

  float m_rowHeight = DefaultRowHeight;
  std::string_view m_items[MaxItems]{};
  int m_itemCount = 0;
  int m_matchingItems[MaxItems]{};
  int m_matchingCount = 0;
  Handle<UIElement> m_topSpacer;
  Handle<VerticalContainer> m_rowGroups[MaxRowGroups]{};
  Handle<UIElement> m_bottomSpacer;
  Handle<UIButton> m_rows[MaxRows]{};
  int m_rowItems[MaxRows]{};
  int m_rowCount = 0;
  std::string m_appliedFilter;
};
} // namespace zorynth

#endif // __UI_VIRTUAL_LIST
