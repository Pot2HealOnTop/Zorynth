#include "assets/SoundAsset.h"
#include <filesystem>

bool zorynth::SoundAsset::Load(std::string_view path, AssetManager &) {
  return m_buffer.loadFromFile(std::filesystem::path(path));
}
