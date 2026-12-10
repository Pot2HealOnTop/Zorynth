#ifndef __DATA_ASSET_EDITOR
#define __DATA_ASSET_EDITOR

#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "editor/EditorAssetList.h"
#include "editor/EditorHistory.h"
#include "editor/EditorSplitLayout.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include "yaml/YamlDocument.h"
#include <SFML/System/Clock.hpp>
#include <string>
#include <string_view>

namespace zorynth {
namespace action {
class UI;
}
class UIInspector;
class UIText;
class UITextField;
class UIWorldView;

class DataAssetEditor : public UIElement,
                        public IUIButtonListener,
                        public FatalListener {
public:
  static constexpr int MaxAssets = EditorAssetList::MaxAssets;

  bool Open(std::string_view path);
  bool Save();
  bool CreateAsset(std::string_view path, std::string_view type);
  bool IsModified() const { return m_isModified; }
  bool IsOpen() const { return !m_openedPath.empty(); }
  std::string_view GetOpenedPath() const { return m_openedPath; }

  void OnButtonPressed(UIButton &button) override;
  void OnFatal() override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;

private:
  void HandleShortcuts(const action::UI &actions);
  void RecordHistory(const action::UI &actions);
  bool UndoChange();
  bool RedoChange();
  void RestoreText(const std::string &text);
  template <typename T> Handle<T> FindPart(std::string_view name);
  void ListAssets();
  bool ListAsset(const std::string &path);
  void ShowStatus(std::string_view message);
  void SetupSplitLayout();
  void RefreshModified();
  void RequestOpen(std::string_view path);
  void Reopen();
  void ShowParticlePreview();
  void EmitPreviewParticles();
  void FitInspectorBesidePreview();

  Handle<EditorAssetList> m_assetList;
  Handle<UITextField> m_search;
  Handle<UIText> m_title;
  Handle<UIText> m_status;
  Handle<UIInspector> m_inspector;
  Handle<UIElement> m_previewFrame;
  Handle<UIWorldView> m_preview;
  AssetHandle<ParticleEffectAsset> m_previewEffect;
  sf::Clock m_previewEmitClock;
  EditorSplitLayout m_splitLayout;
  Handle<UIButton> m_saveButton;
  Handle<UITextField> m_newPath;
  Handle<UITextField> m_newType;
  Handle<UIButton> m_newButton;
  AssetManager *m_assets = nullptr;
  std::string m_paths[MaxAssets];
  int m_pathCount = 0;
  YamlDocument m_document;
  EditorHistory m_history;
  std::string m_openedPath;
  bool m_isModified = false;
  std::string m_discardConfirmationPath;
};
} // namespace zorynth

#endif // __DATA_ASSET_EDITOR
