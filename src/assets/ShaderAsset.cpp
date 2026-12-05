#include "assets/ShaderAsset.h"
#include <filesystem>

bool zorynth::ShaderAsset::Load(std::string_view path, AssetManager &) {
  if (!sf::Shader::isAvailable()) {
    return false;
  }
  return m_shader.loadFromFile(std::filesystem::path(path),
                               sf::Shader::Type::Fragment);
}
