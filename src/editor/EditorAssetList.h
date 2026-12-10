#ifndef __EDITOR_ASSET_LIST
#define __EDITOR_ASSET_LIST

#include "core/Handle.h"
#include "ui/UIScrollView.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class UIButton;
class VerticalContainer;
class ZObject;

class EditorAssetList : public UIScrollView {
public:
  static constexpr int MaxAssets = 512;
  static constexpr int RowsPerGroup = static_cast<int>(MaxChildren);
  static constexpr int MaxRowGroups = 2;
  static constexpr int MaxRows = RowsPerGroup * MaxRowGroups;
  static constexpr float ButtonHeight = 28.f;

  void AddAsset(std::string_view path, AssetManager &assets,
                Handle<ZObject> listener);
  void RemoveAsset(std::string_view path);
  void Filter(std::string_view filter);
  std::string_view FindPath(const UIButton &button) const;
  bool IsFull() const { return m_count >= MaxAssets; }
  int GetCount() const { return m_count; }

protected:
  void PrepareScrolledChildren() override;

private:
  static constexpr int NoAsset = -1;
  static constexpr int Unbound = -2;

  void CreateRowStructure();
  void AddRow(AssetManager &assets, Handle<ZObject> listener);
  void RemoveLastRow();
  void CollectMatchingAssets();
  void UnbindRows();
  int CountShownRows() const;
  int ComputeFirstShownMatch(int shownRowCount) const;
  void BindRow(int row, int asset);
  void SizeRowGroups(int shownRowCount);
  void SizeSpacer(UIElement &spacer, int rowCount) const;
  float MeasureRows(int rowCount) const;
  float GetRowPitch() const { return ButtonHeight + GetSpacing(); }

  std::string_view m_paths[MaxAssets]{};
  int m_count = 0;
  int m_matchingAssets[MaxAssets]{};
  int m_matchingCount = 0;
  Handle<UIElement> m_topSpacer;
  Handle<VerticalContainer> m_rowGroups[MaxRowGroups]{};
  Handle<UIElement> m_bottomSpacer;
  Handle<UIButton> m_rows[MaxRows]{};
  int m_rowAssets[MaxRows]{};
  int m_rowCount = 0;
  std::string m_appliedFilter;
};
} // namespace zorynth

#endif // __EDITOR_ASSET_LIST
