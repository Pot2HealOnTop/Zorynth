#include "assets/TextureAsset.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "yaml/YamlHierarchy.h"
#include <filesystem>
#include <string>
#include <system_error>

void zorynth::TextureSettings::Describe(FieldVisitor &visitor) {
  visitor.Field("repeated", Repeated);
  visitor.Field("smooth", Smooth);
  visitor.Field("mipmap", Mipmap);
}

bool zorynth::TextureAsset::Load(std::string_view path, AssetManager &assets) {
  if (!m_texture.loadFromFile(std::filesystem::path(path))) {
    return false;
  }
  std::filesystem::path settingsPath(path);
  settingsPath.replace_extension(TextureSettings::Extension);
  std::error_code error;
  if (std::filesystem::is_regular_file(settingsPath, error)) {
    YamlHierarchy hierarchy;
    hierarchy.Load(settingsPath.generic_string());
    hierarchy.ReadFields(m_settings, assets);
  }
  ApplySettings(path);
  return true;
}

void zorynth::TextureAsset::ApplySettings(std::string_view path) {
  m_texture.setRepeated(m_settings.Repeated);
  m_texture.setSmooth(m_settings.Smooth);
  if (m_settings.Mipmap && !m_texture.generateMipmap()) {
    Fatal("TextureAsset::ApplySettings: cannot generate mipmaps for " +
          std::string(path));
  }
}
