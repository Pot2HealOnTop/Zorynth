#include "editor/EditorAssetList.h"
#include "assets/AssetManager.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "core/TextSearch.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIContainer.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"

namespace {
REGISTER_UI_ELEMENT(EditorAssetList);
} // namespace

void zorynth::EditorAssetList::AddAsset(std::string_view path,
                                        AssetManager &assets,
                                        Handle<ZObject> listener) {
  if (IsFull()) {
    Fatal("EditorAssetList::AddAsset: capacity exceeded");
  }
  if (!m_topSpacer.IsValid()) {
    CreateRowStructure();
  }
  m_paths[m_count] = path;
  m_count++;
  if (m_rowCount < MaxRows) {
    AddRow(assets, listener);
  }
  CollectMatchingAssets();
}

void zorynth::EditorAssetList::RemoveAsset(std::string_view path) {
  for (int index = 0; index < m_count; index++) {
    if (m_paths[index].data() != path.data()) {
      continue;
    }
    for (int next = index + 1; next < m_count; next++) {
      m_paths[next - 1] = m_paths[next];
    }
    m_count--;
    m_paths[m_count] = {};
    if (m_rowCount > m_count) {
      RemoveLastRow();
    }
    CollectMatchingAssets();
    return;
  }
  Fatal("EditorAssetList::RemoveAsset: unknown path");
}

void zorynth::EditorAssetList::Filter(std::string_view filter) {
  if (filter == m_appliedFilter) {
    return;
  }
  m_appliedFilter = filter;
  CollectMatchingAssets();
}

std::string_view
zorynth::EditorAssetList::FindPath(const UIButton &button) const {
  for (int row = 0; row < m_rowCount; row++) {
    if (&m_rows[row].Get() == &button && m_rowAssets[row] >= 0) {
      return m_paths[m_rowAssets[row]];
    }
  }
  return {};
}

void zorynth::EditorAssetList::PrepareScrolledChildren() {
  if (!m_topSpacer.IsValid()) {
    return;
  }
  const int shownRowCount = CountShownRows();
  const int firstMatch = ComputeFirstShownMatch(shownRowCount);
  for (int row = 0; row < m_rowCount; row++) {
    const bool isShown = row < shownRowCount;
    BindRow(row, isShown ? m_matchingAssets[firstMatch + row] : NoAsset);
  }
  SizeRowGroups(shownRowCount);
  SizeSpacer(m_topSpacer.Get(), firstMatch);
  SizeSpacer(m_bottomSpacer.Get(),
             m_matchingCount - firstMatch - shownRowCount);
}

void zorynth::EditorAssetList::CreateRowStructure() {
  m_topSpacer = AddChild<UIElement>();
  for (int group = 0; group < MaxRowGroups; group++) {
    m_rowGroups[group] = AddChild<VerticalContainer>();
    m_rowGroups[group].Get().SetSpacing(GetSpacing());
  }
  m_bottomSpacer = AddChild<UIElement>();
}

void zorynth::EditorAssetList::AddRow(AssetManager &assets,
                                      Handle<ZObject> listener) {
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::EditorEditorButtonUI.GetKey());
  UIElement &group = m_rowGroups[m_rowCount / RowsPerGroup].Get();
  const Handle<UIButton> button =
      layout->Instantiate(group, assets).Cast<UIButton>();
  button.Get().SetSize({0.f, ButtonHeight});
  button.Get().SetVisible(false);
  button.Get().Subscribe(listener);
  m_rows[m_rowCount] = button;
  m_rowAssets[m_rowCount] = NoAsset;
  m_rowCount++;
}

void zorynth::EditorAssetList::RemoveLastRow() {
  m_rowCount--;
  UIElement &group = m_rowGroups[m_rowCount / RowsPerGroup].Get();
  group.RemoveChild(m_rows[m_rowCount].Cast<UIElement>());
  m_rows[m_rowCount].Reset();
}

void zorynth::EditorAssetList::CollectMatchingAssets() {
  m_matchingCount = 0;
  for (int index = 0; index < m_count; index++) {
    if (ContainsIgnoringCase(m_paths[index], m_appliedFilter)) {
      m_matchingAssets[m_matchingCount] = index;
      m_matchingCount++;
    }
  }
  UnbindRows();
}

void zorynth::EditorAssetList::UnbindRows() {
  for (int row = 0; row < m_rowCount; row++) {
    m_rowAssets[row] = Unbound;
  }
}

int zorynth::EditorAssetList::CountShownRows() const {
  const int fittingRowCount =
      static_cast<int>(GetRect().size.y / GetRowPitch()) + 2;
  int shownRowCount =
      fittingRowCount < m_rowCount ? fittingRowCount : m_rowCount;
  if (shownRowCount > m_matchingCount) {
    shownRowCount = m_matchingCount;
  }
  return shownRowCount;
}

int zorynth::EditorAssetList::ComputeFirstShownMatch(int shownRowCount) const {
  const int lastFirstMatch = m_matchingCount - shownRowCount;
  const int scrolledMatch =
      static_cast<int>((GetScroll() - GetPadding()) / GetRowPitch());
  if (scrolledMatch < 0) {
    return 0;
  }
  return scrolledMatch < lastFirstMatch ? scrolledMatch : lastFirstMatch;
}

void zorynth::EditorAssetList::BindRow(int row, int asset) {
  if (m_rowAssets[row] == asset) {
    return;
  }
  m_rowAssets[row] = asset;
  UIButton &button = m_rows[row].Get();
  button.SetVisible(asset != NoAsset);
  if (asset != NoAsset) {
    button.FindChild<UIText>("label").Get().SetString(m_paths[asset]);
  }
}

void zorynth::EditorAssetList::SizeRowGroups(int shownRowCount) {
  for (int group = 0; group < MaxRowGroups; group++) {
    int groupRowCount = shownRowCount - group * RowsPerGroup;
    groupRowCount = groupRowCount < 0 ? 0 : groupRowCount;
    groupRowCount = groupRowCount < RowsPerGroup ? groupRowCount : RowsPerGroup;
    SizeSpacer(m_rowGroups[group].Get(), groupRowCount);
  }
}

void zorynth::EditorAssetList::SizeSpacer(UIElement &spacer,
                                          int rowCount) const {
  spacer.SetVisible(rowCount > 0);
  spacer.SetSize({0.f, MeasureRows(rowCount)});
}

float zorynth::EditorAssetList::MeasureRows(int rowCount) const {
  if (rowCount <= 0) {
    return 0.f;
  }
  return static_cast<float>(rowCount) * GetRowPitch() - GetSpacing();
}
