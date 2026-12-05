#ifndef __SHADER_ASSET
#define __SHADER_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include <SFML/Graphics/Shader.hpp>
#include <string_view>

namespace zorynth {
class AssetManager;

class ShaderAsset : public Asset {
public:
  explicit ShaderAsset(AssetKey<ShaderAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  sf::Shader &GetShader() const { return m_shader; }

private:
  mutable sf::Shader m_shader;
};
} // namespace zorynth

#endif // __SHADER_ASSET
