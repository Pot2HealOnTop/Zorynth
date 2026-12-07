#include "core/SceneLoader.h"
#include "core/Fatal.h"

void zorynth::SceneLoader::RequestLoad(AssetKey<SceneAsset> scene) {
  if (scene.IsNull()) {
    Fatal("SceneLoader::RequestLoad: null scene key");
  }
  m_pendingScene = scene;
}

zorynth::AssetKey<zorynth::SceneAsset> zorynth::SceneLoader::TakePendingLoad() {
  const AssetKey<SceneAsset> scene = m_pendingScene;
  m_pendingScene = {};
  return scene;
}
