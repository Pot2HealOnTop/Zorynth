#include "assets/TextureAsset.h"
#include <filesystem>

bool zorynth::TextureAsset::Load(std::string_view path) {
  return m_texture.loadFromFile(std::filesystem::path(path));
}
