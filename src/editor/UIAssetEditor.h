#ifndef __UI_ASSET_EDITOR
#define __UI_ASSET_EDITOR

#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class UIButton;
class UIScrollView;
class UIText;

class UIAssetEditor : public UIElement, public IUIButtonListener {
public:
  static constexpr int MaxListedAssets = static_cast<int>(MaxChildren);
  static constexpr std::string_view EditorAssetFolder = "assets/editor/";

  bool Open(std::string_view path);
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }
  YamlDocument &GetDocument() { return m_document; }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;

private:
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListAssets(AssetManager &assets);
  void AddAssetButton(std::string_view path, AssetManager &assets);
  void ShowStatus(std::string_view message);

  Handle<UIScrollView> m_assetList;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UIButton> m_assetButtons[MaxListedAssets]{};
  std::string_view m_assetPaths[MaxListedAssets]{};
  int m_assetCount = 0;
  YamlDocument m_document;
  std::string m_openedPath;
};
} // namespace zorynth

#endif // __UI_ASSET_EDITOR
