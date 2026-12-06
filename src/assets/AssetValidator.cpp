#include "assets/AssetValidator.h"
#include "assets/Animation.h"
#include "assets/AssetManager.h"
#include "assets/DataSourcesAsset.h"
#include "assets/EntityAsset.h"
#include "assets/FontAsset.h"
#include "assets/SceneAsset.h"
#include "assets/ShaderAsset.h"
#include "assets/TextureAsset.h"
#include "assets/UIAsset.h"
#include "core/World.h"
#include "generated/AssetCatalog.h"
#include "ui/UIRoot.h"
#include "ui/UIScreen.h"
#include <array>
#include <cstddef>

namespace {
template <typename T, std::size_t Count>
int LoadAll(
    const std::array<const zorynth::AssetDeclaration<T> *, Count> &declarations,
    zorynth::AssetManager &assets) {
  for (std::size_t index = 0; index < Count; index++) {
    const zorynth::AssetHandle<T> asset =
        assets.Load(declarations[index]->GetKey());
  }
  return static_cast<int>(Count);
}

template <typename T, std::size_t Count>
int SpawnAll(
    const std::array<const zorynth::AssetDeclaration<T> *, Count> &declarations,
    zorynth::AssetManager &assets) {
  for (std::size_t index = 0; index < Count; index++) {
    const zorynth::AssetHandle<T> asset =
        assets.Load(declarations[index]->GetKey());
    zorynth::World world(assets);
    asset->Spawn(world, assets);
  }
  return static_cast<int>(Count);
}

template <std::size_t Count>
int ApplyAll(
    const std::array<const zorynth::AssetDeclaration<zorynth::UIAsset> *, Count>
        &declarations,
    zorynth::AssetManager &assets) {
  for (std::size_t index = 0; index < Count; index++) {
    const zorynth::AssetHandle<zorynth::UIAsset> asset =
        assets.Load(declarations[index]->GetKey());
    zorynth::UIRoot root;
    if (asset->HasRootType()) {
      asset->Instantiate(root.GetRoot().Get(), assets);
    } else {
      root.PushScreen(*asset, assets);
    }
  }
  return static_cast<int>(Count);
}
} // namespace

int zorynth::AssetValidator::ValidateCatalog() {
  AssetManager assets;
  assets.RegisterCatalog();
  int validated = 0;
  validated += LoadAll(catalog::Textures, assets);
  validated += LoadAll(catalog::Shaders, assets);
  validated += LoadAll(catalog::Fonts, assets);
  validated += LoadAll(catalog::Animations, assets);
  validated += SpawnAll(catalog::Entities, assets);
  validated += SpawnAll(catalog::Scenes, assets);
  validated += LoadAll(catalog::DataSourceAssets, assets);
  validated += ApplyAll(catalog::UIs, assets);
  return validated;
}
