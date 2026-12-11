#include "assets/SceneAsset.h"
#include "assets/SoftAsset.h"
#include "core/Fatal.h"
#include "ui/UICommand.h"
#include "ui/UIElement.h"
#include "ui/UIRoot.h"

namespace {
UI_COMMAND("load_scene", LoadScene, zorynth::UIElement &opener,
           const zorynth::SoftAsset<zorynth::SceneAsset> &scene) {
  if (scene.IsNull()) {
    zorynth::Fatal("load_scene: no scene to load");
  }
  zorynth::UIRoot *root = zorynth::UIRoot::FindOwner(opener);
  if (root == nullptr) {
    zorynth::Fatal("load_scene: the opener is not in a UI root");
  }
  root->LoadScene(scene.GetKey());
}

UI_COMMAND("quit_game", QuitGame, zorynth::UIElement &opener) {
  zorynth::UIRoot *root = zorynth::UIRoot::FindOwner(opener);
  if (root == nullptr) {
    zorynth::Fatal("quit_game: the opener is not in a UI root");
  }
  root->QuitGame();
}
} // namespace
