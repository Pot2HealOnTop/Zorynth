#include "editor/UIAssetEditor.h"
#include "assets/AssetManager.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIScrollView.h"
#include "ui/UIText.h"
#include <cstddef>

namespace {
REGISTER_UI_ELEMENT(UIAssetEditor);

constexpr float AssetButtonHeight = 28.f;
} // namespace

void zorynth::UIAssetEditor::Open(std::string_view path) {
  m_document.Load(path);
  m_openedPath = path;
  m_title.Get().SetString(m_openedPath);
}

void zorynth::UIAssetEditor::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_assetCount; index++) {
    if (&m_assetButtons[index].Get() == &button) {
      Open(m_assetPaths[index]);
      return;
    }
  }
}

void zorynth::UIAssetEditor::OnInitialize(const GameContext &context) {
  m_assetList = FindPart<UIScrollView>("asset_list");
  m_title = FindPart<UIText>("title");
  ListAssets(context.Assets);
}

template <typename T>
zorynth::Handle<T> zorynth::UIAssetEditor::FindPart(std::string_view name) {
  const Handle<T> part = FindChild<T>(name);
  if (!part.IsValid()) {
    Fatal("UIAssetEditor: missing element '" + std::string(name) + "'");
  }
  return part;
}

void zorynth::UIAssetEditor::ListAssets(AssetManager &assets) {
  for (std::size_t index = 0; index < catalog::UIs.size(); index++) {
    const std::string_view path = catalog::UIs[index]->GetPath();
    if (!path.starts_with(EditorAssetFolder)) {
      AddAssetButton(path, assets);
    }
  }
}

void zorynth::UIAssetEditor::AddAssetButton(std::string_view path,
                                            AssetManager &assets) {
  if (m_assetCount >= MaxListedAssets) {
    Fatal("UIAssetEditor::AddAssetButton: too many UI assets to list");
  }
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::UiTextButtonUI.GetKey());
  const Handle<UIButton> button =
      layout->Instantiate(m_assetList.Get(), assets).Cast<UIButton>();
  button.Get().SetSize({0.f, AssetButtonHeight});
  button.Get().FindChild<UIText>("label").Get().SetString(path);
  button.Get().Subscribe(HandleOf<ZObject>(*this));
  m_assetButtons[m_assetCount] = button;
  m_assetPaths[m_assetCount] = path;
  m_assetCount++;
}
