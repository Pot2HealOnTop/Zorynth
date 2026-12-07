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

private:
  AssetKey<SceneAsset> m_pendingScene{};
};
} // namespace zorynth

#endif // __SCENE_LOADER
