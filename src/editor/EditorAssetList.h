#ifndef __EDITOR_ASSET_LIST
#define __EDITOR_ASSET_LIST

#include "core/Handle.h"
#include "ui/UIVirtualList.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class UIButton;
class ZObject;

class EditorAssetList : public UIVirtualList {
public:
  static constexpr int MaxAssets = MaxItems;

  void AddAsset(std::string_view path, AssetManager &assets,
                Handle<ZObject> listener);
  void RemoveAsset(std::string_view path) { RemoveItem(path); }
  std::string_view FindPath(const UIButton &button) const;
  int GetCount() const { return GetItemCount(); }
};
} // namespace zorynth

#endif // __EDITOR_ASSET_LIST
