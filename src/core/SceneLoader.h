#ifndef __SCENE_LOADER
#define __SCENE_LOADER

#include "assets/AssetKey.h"

namespace zorynth {
class SceneAsset;

class SceneLoader {
public:
  void RequestLoad(AssetKey<SceneAsset> scene);
  bool HasPendingLoad() const { return !m_pendingScene.IsNull(); }
  AssetKey<SceneAsset> TakePendingLoad();

  void RequestQuit() { m_isQuitRequested = true; }
  bool IsQuitRequested() const { return m_isQuitRequested; }

private:
  AssetKey<SceneAsset> m_pendingScene{};
  bool m_isQuitRequested = false;
};
} // namespace zorynth

#endif // __SCENE_LOADER
