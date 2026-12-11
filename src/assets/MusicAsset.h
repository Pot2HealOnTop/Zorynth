#ifndef __MUSIC_ASSET
#define __MUSIC_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;

class MusicAsset : public Asset {
public:
  explicit MusicAsset(AssetKey<MusicAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  const std::string &GetPath() const { return m_path; }

private:
  std::string m_path;
};
} // namespace zorynth

#endif // __MUSIC_ASSET
