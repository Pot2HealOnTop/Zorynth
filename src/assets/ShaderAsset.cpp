#include "assets/ShaderAsset.h"
#include <filesystem>

namespace {
constexpr std::string_view VertexExtension = ".vert";
} // namespace

bool zorynth::ShaderAsset::Load(std::string_view path, AssetManager &) {
  if (!sf::Shader::isAvailable()) {
    return false;
  }
  const sf::Shader::Type type = path.ends_with(VertexExtension)
                                    ? sf::Shader::Type::Vertex
                                    : sf::Shader::Type::Fragment;
  return m_shader.loadFromFile(std::filesystem::path(path), type);
}
