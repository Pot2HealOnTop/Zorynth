#include "assets/AssetValidator.h"
#include "assets/Animation.h"
#include "assets/AssetManager.h"
#include "assets/DataSourcesAsset.h"
#include "assets/EntityAsset.h"
#include "assets/FontAsset.h"
#include "assets/MusicAsset.h"
#include "assets/SceneAsset.h"
#include "assets/ShaderAsset.h"
#include "assets/SoundAsset.h"
#include "assets/SoftAsset.h"
#include "assets/TextureAsset.h"
#include "assets/UIAsset.h"
#include "core/World.h"
#include "generated/AssetCatalog.h"
#include "ui/UIRoot.h"
#include "ui/UIScreen.h"
#include <array>
#include <cstddef>
#include <string_view>

namespace {
constexpr std::string_view EditorAssetFolder = "assets/editor/";
constexpr std::string_view AssetFolder = "assets";
constexpr std::string_view UIExtension = ".ui.yaml";
constexpr std::string_view EntityExtension = ".entity.yaml";

#ifdef ZORYNTH_EDITOR
constexpr bool IsEditorBuild = true;
#else
constexpr bool IsEditorBuild = false;
#endif

bool IsValidatedInThisBuild(std::string_view path) {
  return IsEditorBuild || !path.starts_with(EditorAssetFolder);
}

template <typename T, std::size_t Count>
int LoadAll(
    const std::array<const zorynth::AssetDeclaration<T> *, Count> &declarations,
    zorynth::AssetManager &assets) {
  int validated = 0;
  for (std::size_t index = 0; index < Count; index++) {
    if (!IsValidatedInThisBuild(declarations[index]->GetPath())) {
      continue;
    }
    const zorynth::AssetHandle<T> asset =
        assets.Load(declarations[index]->GetKey());
    validated++;
  }
  return validated;
}

template <typename T, std::size_t Count>
int SpawnAll(
    const std::array<const zorynth::AssetDeclaration<T> *, Count> &declarations,
    zorynth::AssetManager &assets) {
  int validated = 0;
  for (std::size_t index = 0; index < Count; index++) {
    if (!IsValidatedInThisBuild(declarations[index]->GetPath())) {
      continue;
    }
    const zorynth::AssetHandle<T> asset =
        assets.Load(declarations[index]->GetKey());
    zorynth::World world(assets);
    asset->Spawn(world, assets);
    validated++;
  }
  return validated;
}

void ApplyUI(const zorynth::UIAsset &asset, zorynth::AssetManager &assets) {
  zorynth::UIRoot root;
  if (asset.HasRootType()) {
    asset.Instantiate(root.GetRoot().Get(), assets);
  } else {
    root.PushScreen(asset, assets);
  }
}

void RegisterUnlistedFiles(zorynth::AssetManager &assets) {
  assets.RegisterUnlistedFiles<zorynth::UIAsset>(AssetFolder, UIExtension);
  assets.RegisterUnlistedFiles<zorynth::EntityAsset>(AssetFolder,
                                                     EntityExtension);
}

int ApplyUnlistedUIs(zorynth::AssetManager &assets) {
  int validated = 0;
  for (std::size_t index = 0; index < assets.GetRuntimeFileCount(); index++) {
    const zorynth::SoftAsset<zorynth::UIAsset> asset =
        assets.FindByPath<zorynth::UIAsset>(assets.GetRuntimeFile(index));
    if (asset.GetKey().IsNull()) {
      continue;
    }
    ApplyUI(*assets.Load(asset.GetKey()), assets);
    validated++;
  }
  return validated;
}

int SpawnUnlistedEntities(zorynth::AssetManager &assets) {
  int validated = 0;
  for (std::size_t index = 0; index < assets.GetRuntimeFileCount(); index++) {
    const zorynth::SoftAsset<zorynth::EntityAsset> asset =
        assets.FindByPath<zorynth::EntityAsset>(assets.GetRuntimeFile(index));
    if (asset.GetKey().IsNull()) {
      continue;
    }
    zorynth::World world(assets);
    assets.Load(asset.GetKey())->Spawn(world, assets);
    validated++;
  }
  return validated;
}

template <std::size_t Count>
int ApplyAll(
    const std::array<const zorynth::AssetDeclaration<zorynth::UIAsset> *, Count>
        &declarations,
    zorynth::AssetManager &assets) {
  int validated = 0;
  for (std::size_t index = 0; index < Count; index++) {
    if (!IsValidatedInThisBuild(declarations[index]->GetPath())) {
      continue;
    }
    ApplyUI(*assets.Load(declarations[index]->GetKey()), assets);
    validated++;
  }
  return validated;
}
} // namespace

int zorynth::AssetValidator::ValidateCatalog() {
  AssetManager assets;
  assets.RegisterCatalog();
  if (IsEditorBuild) {
    RegisterUnlistedFiles(assets);
  }
  int validated = 0;
  validated += LoadAll(catalog::Textures, assets);
  validated += LoadAll(catalog::Shaders, assets);
  validated += LoadAll(catalog::Fonts, assets);
  validated += LoadAll(catalog::Sounds, assets);
  validated += LoadAll(catalog::Musics, assets);
  validated += LoadAll(catalog::Animations, assets);
  validated += LoadAll(catalog::CameraShakes, assets);
  validated += SpawnAll(catalog::Entities, assets);
  validated += LoadAll(catalog::EntityWaves, assets);
  validated += LoadAll(catalog::Skills, assets);
  validated += LoadAll(catalog::ParticleEffects, assets);
  validated += LoadAll(catalog::SkillPools, assets);
  validated += LoadAll(catalog::TextScrolls, assets);
  validated += SpawnAll(catalog::Scenes, assets);
  validated += LoadAll(catalog::DataSourceAssets, assets);
  validated += ApplyAll(catalog::UIs, assets);
  if (IsEditorBuild) {
    validated += ApplyUnlistedUIs(assets);
    validated += SpawnUnlistedEntities(assets);
  }
  return validated;
}

void zorynth::AssetValidator::ValidateScene(std::string_view path) {
  AssetManager assets;
  assets.RegisterCatalog();
  const SoftAsset<SceneAsset> scene = assets.RegisterFile<SceneAsset>(path);
  const AssetHandle<SceneAsset> asset = assets.Load(scene.GetKey());
  World world(assets);
  asset->Spawn(world, assets);
}
