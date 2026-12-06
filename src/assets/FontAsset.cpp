#include "assets/FontAsset.h"
#include <filesystem>

bool zorynth::FontAsset::Load(std::string_view path, AssetManager &) {
  if (!m_font.openFromFile(std::filesystem::path(path))) {
    return false;
  }
  m_font.setSmooth(false);
  return true;
}
