#ifndef __SOUND_ASSET
#define __SOUND_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <SFML/Audio/SoundBuffer.hpp>
#include <string_view>

namespace zorynth {
class AssetManager;

class SoundAsset : public Asset {
public:
  explicit SoundAsset(AssetKey<SoundAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  const sf::SoundBuffer &GetBuffer() const { return m_buffer; }

private:
  sf::SoundBuffer m_buffer;
};
} // namespace zorynth

#endif // __SOUND_ASSET
