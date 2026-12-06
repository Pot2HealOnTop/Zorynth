#include "assets/AssetValidator.h"
#include "core/Game.h"
#include "generated/AssetCatalog.h"
#include <cstdio>
#include <string_view>

namespace {
constexpr std::string_view ValidateOption = "--validate";

int RunValidation() {
  const int validated = zorynth::AssetValidator::ValidateCatalog();
  std::printf("asset validation: %d assets valid\n", validated);
  return 0;
}

int RunGame(zorynth::AssetKey<zorynth::SceneAsset> startScene) {
  static zorynth::Game game(startScene);
  game.Initialize();
  game.Update();
  game.CleanUp();
  return 0;
}
} // namespace

int main(int argc, char **argv) {
  if (argc == 2 && argv[1] == ValidateOption) {
    return RunValidation();
  }
  if (argc != 1) {
    std::fprintf(stderr, "usage: %s [%s]\n", argv[0], ValidateOption.data());
    return 1;
  }
#ifdef ZORYNTH_EDITOR
  return RunGame(zorynth::catalog::ScenesEditorScene.GetKey());
#else
  return RunGame(zorynth::catalog::ScenesMainScene.GetKey());
#endif
}
