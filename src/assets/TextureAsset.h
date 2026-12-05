#ifndef __TEXTURE_ASSET
#define __TEXTURE_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <SFML/Graphics/Texture.hpp>
#include <string_view>

namespace zorynth {
class AssetManager;

class TextureAsset : public Asset {
public:
  explicit TextureAsset(AssetKey<TextureAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  const sf::Texture &GetTexture() const { return m_texture; }

private:
  sf::Texture m_texture;
};
} // namespace zorynth

#endif // __TEXTURE_ASSET
