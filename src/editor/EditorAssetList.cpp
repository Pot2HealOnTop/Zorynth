#include "editor/EditorAssetList.h"
#include "assets/AssetManager.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"
#include <cctype>
#include <cstddef>

namespace {
REGISTER_UI_ELEMENT(EditorAssetList);

char ToLower(char character) {
  return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
}

bool ContainsIgnoringCase(std::string_view text, std::string_view pattern) {
  if (pattern.size() > text.size()) {
    return false;
  }
  for (std::size_t start = 0; start + pattern.size() <= text.size(); start++) {
    std::size_t matched = 0;
    while (matched < pattern.size() &&
           ToLower(text[start + matched]) == ToLower(pattern[matched])) {
      matched++;
    }
    if (matched == pattern.size()) {
      return true;
    }
  }
  return false;
}
} // namespace

void zorynth::EditorAssetList::AddAsset(std::string_view path,
                                        AssetManager &assets,
                                        Handle<ZObject> listener) {
  if (IsFull()) {
    Fatal("EditorAssetList::AddAsset: capacity exceeded");
  }
  const AssetHandle<UIAsset> layout =
      assets.Load(catalog::EditorEditorButtonUI.GetKey());
  const Handle<UIButton> button =
      layout->Instantiate(*this, assets).Cast<UIButton>();
  button.Get().SetSize({0.f, ButtonHeight});
  button.Get().FindChild<UIText>("label").Get().SetString(path);
  button.Get().Subscribe(listener);
  m_buttons[m_count] = button;
  m_paths[m_count] = path;
  m_count++;
}

void zorynth::EditorAssetList::RemoveAsset(std::string_view path) {
  for (int index = 0; index < m_count; index++) {
    if (m_paths[index].data() != path.data()) {
      continue;
    }
    RemoveChild(m_buttons[index].Cast<UIElement>());
    for (int next = index + 1; next < m_count; next++) {
      m_buttons[next - 1] = m_buttons[next];
      m_paths[next - 1] = m_paths[next];
    }
    m_count--;
    m_buttons[m_count].Reset();
    m_paths[m_count] = {};
    return;
  }
  Fatal("EditorAssetList::RemoveAsset: unknown path");
}

void zorynth::EditorAssetList::Filter(std::string_view filter) {
  if (filter == m_appliedFilter) {
    return;
  }
  m_appliedFilter = filter;
  for (int index = 0; index < m_count; index++) {
    m_buttons[index].Get().SetVisible(
        ContainsIgnoringCase(m_paths[index], filter));
  }
}

std::string_view
zorynth::EditorAssetList::FindPath(const UIButton &button) const {
  for (int index = 0; index < m_count; index++) {
    if (&m_buttons[index].Get() == &button) {
      return m_paths[index];
    }
  }
  return {};
}
