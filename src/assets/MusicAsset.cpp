#include "assets/MusicAsset.h"
#include <SFML/Audio/InputSoundFile.hpp>
#include <filesystem>

bool zorynth::MusicAsset::Load(std::string_view path, AssetManager &) {
  sf::InputSoundFile file;
  if (!file.openFromFile(std::filesystem::path(path))) {
    return false;
  }
  m_path = std::string(path);
  return true;
}
