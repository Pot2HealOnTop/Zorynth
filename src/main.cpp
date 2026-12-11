#include "assets/AssetValidator.h"
#include "core/Game.h"
#include "generated/AssetCatalog.h"
#include <cstdio>
#include <string_view>

namespace {
constexpr std::string_view ValidateOption = "--validate";
constexpr std::string_view ValidateSceneOption = "--validate-scene";

int RunValidation() {
  const int validated = zorynth::AssetValidator::ValidateCatalog();
  std::printf("asset validation: %d assets valid\n", validated);
  return 0;
}

int RunSceneValidation(std::string_view path) {
  zorynth::AssetValidator::ValidateScene(path);
  std::printf("scene validation: %s valid\n", path.data());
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
  if (argc == 3 && argv[1] == ValidateSceneOption) {
    return RunSceneValidation(argv[2]);
  }
  if (argc != 1) {
    std::fprintf(stderr, "usage: %s [%s | %s <scene>]\n", argv[0],
                 ValidateOption.data(), ValidateSceneOption.data());
    return 1;
  }
#ifdef ZORYNTH_EDITOR
  return RunGame(zorynth::catalog::EditorMainScene.GetKey());
#else
  return RunGame(zorynth::catalog::ScenesMenuScene.GetKey());
#endif
}
