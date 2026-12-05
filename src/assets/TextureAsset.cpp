#include "assets/TextureAsset.h"
#include <filesystem>

bool zorynth::TextureAsset::Load(std::string_view path, AssetManager &) {
  if (!m_texture.loadFromFile(std::filesystem::path(path))) {
    return false;
  }
  m_texture.setRepeated(true);
  return true;
}
