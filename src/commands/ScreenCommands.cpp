#include "assets/AssetHandle.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "ui/UICommand.h"
#include "ui/UIElement.h"
#include "ui/UIRoot.h"
#include "ui/UIScreen.h"

namespace {
UI_COMMAND("open_screen", OpenScreen, zorynth::UIElement &opener,
           const zorynth::AssetHandle<zorynth::UIAsset> &layout,
           const zorynth::UIPassedSources &sources) {
  if (!layout.IsValid()) {
    zorynth::Fatal("open_screen: no UI asset to open");
  }
  zorynth::UIRoot *root = zorynth::UIRoot::FindOwner(opener);
  if (root == nullptr) {
    zorynth::Fatal("open_screen: the opener is not in a UI root");
  }
  const zorynth::Handle<zorynth::UIScreen> screen = root->OpenScreen(*layout);
  sources.PassTo(screen.Get());
}

UI_COMMAND("close_screen", CloseScreen, zorynth::UIElement &element) {
  zorynth::UIElement *current = &element;
  while (dynamic_cast<zorynth::UIScreen *>(current) == nullptr) {
    if (!current->GetParent().IsValid()) {
      zorynth::Fatal("close_screen: the element is not in a screen");
    }
    current = &current->GetParent().Get();
  }
  static_cast<zorynth::UIScreen *>(current)->Close();
}
} // namespace
