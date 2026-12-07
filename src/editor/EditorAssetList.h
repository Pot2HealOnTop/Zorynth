#ifndef __EDITOR_ASSET_LIST
#define __EDITOR_ASSET_LIST

#include "core/Handle.h"
#include "ui/UIScrollView.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class UIButton;
class ZObject;

class EditorAssetList : public UIScrollView {
public:
  static constexpr int MaxAssets = static_cast<int>(MaxChildren);
  static constexpr float ButtonHeight = 28.f;

  void AddAsset(std::string_view path, AssetManager &assets,
                Handle<ZObject> listener);
  void RemoveAsset(std::string_view path);
  void Filter(std::string_view filter);
  std::string_view FindPath(const UIButton &button) const;
  bool IsFull() const { return m_count >= MaxAssets; }
  int GetCount() const { return m_count; }

private:
  Handle<UIButton> m_buttons[MaxAssets]{};
  std::string_view m_paths[MaxAssets]{};
  int m_count = 0;
  std::string m_appliedFilter;
};
} // namespace zorynth

#endif // __EDITOR_ASSET_LIST
