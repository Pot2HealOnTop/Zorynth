#ifndef __FONT_ASSET
#define __FONT_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <SFML/Graphics/Font.hpp>
#include <string_view>

namespace zorynth {
class AssetManager;

class FontAsset : public Asset {
public:
  explicit FontAsset(AssetKey<FontAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  const sf::Font &GetFont() const { return m_font; }

private:
  sf::Font m_font;
};
} // namespace zorynth

#endif // __FONT_ASSET
