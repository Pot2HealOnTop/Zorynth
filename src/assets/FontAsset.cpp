#include "assets/FontAsset.h"
#include <filesystem>

bool zorynth::FontAsset::Load(std::string_view path, AssetManager &) {
  return m_font.openFromFile(std::filesystem::path(path));
}
