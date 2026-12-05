#ifndef __TEXTURE_ASSET
#define __TEXTURE_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <SFML/Graphics/Texture.hpp>
#include <string_view>

namespace zorynth {
class AssetManager;
class FieldVisitor;

struct TextureSettings {
  static constexpr std::string_view Extension = ".texture.yaml";

  bool Repeated = false;
  bool Smooth = false;
  bool Mipmap = false;

  void Describe(FieldVisitor &visitor);
};

class TextureAsset : public Asset {
public:
  explicit TextureAsset(AssetKey<TextureAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  const sf::Texture &GetTexture() const { return m_texture; }
  const TextureSettings &GetSettings() const { return m_settings; }

private:
  void ApplySettings(std::string_view path);

  sf::Texture m_texture;
  TextureSettings m_settings{};
};
} // namespace zorynth

#endif // __TEXTURE_ASSET
