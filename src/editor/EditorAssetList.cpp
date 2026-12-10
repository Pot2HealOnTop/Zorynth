#include "editor/EditorAssetList.h"
#include "assets/AssetManager.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"

namespace {
REGISTER_UI_ELEMENT(EditorAssetList);
} // namespace

void zorynth::EditorAssetList::AddAsset(std::string_view path,
                                        AssetManager &assets,
                                        Handle<ZObject> listener) {
  if (IsFull()) {
    Fatal("EditorAssetList::AddAsset: capacity exceeded");
  }
  AddItem(path);
  if (!NeedsRow()) {
    return;
  }
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::EditorEditorButtonUI.GetKey());
  const Handle<UIButton> button =
      layout->Instantiate(GetNextRowParent(), assets).Cast<UIButton>();
  button.Get().Subscribe(listener);
  AddRow(button);
}

std::string_view
zorynth::EditorAssetList::FindPath(const UIButton &button) const {
  const int item = FindItem(button);
  return item == NoItem ? std::string_view() : GetItem(item);
}
