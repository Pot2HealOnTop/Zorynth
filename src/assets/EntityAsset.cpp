#include "assets/EntityAsset.h"
#include <filesystem>
#include <string>
#include <system_error>

bool zorynth::EntityAsset::Load(std::string_view path, AssetManager &) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_hierarchy.Load(path);
  for (int level = 0; level < m_hierarchy.GetCount(); level++) {
    CheckLevel(m_hierarchy.GetRoot(level));
  }
  return true;
}

zorynth::YamlNode zorynth::EntityAsset::GetComponents(int level) const {
  const YamlNode root = m_hierarchy.GetRoot(level);
  return root.IsValid() ? root.Find(ComponentsKey) : YamlNode{};
}

void zorynth::EntityAsset::AddLayersTo(ComponentLayers &layers) const {
  for (int level = 0; level < GetLevelCount(); level++) {
    layers.Add(GetComponents(level));
  }
}

zorynth::Handle<zorynth::Entity>
zorynth::EntityAsset::Spawn(World &world, AssetManager &assets) const {
  ComponentLayers layers;
  AddLayersTo(layers);
  return layers.Spawn(world, assets);
}

void zorynth::EntityAsset::CheckLevel(YamlNode root) {
  if (!root.IsValid()) {
    return;
  }
  const int count = root.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = root.GetKey(index);
    const std::string_view name = key.GetScalar();
    if (name == ComponentsKey) {
      ComponentLayers::Check(root.GetValue(index));
    } else if (name != YamlHierarchy::ParentKey) {
      key.Fail("unknown key '" + std::string(name) + "', expected '" +
               std::string(YamlHierarchy::ParentKey) + "' or '" +
               std::string(ComponentsKey) + "'");
    }
  }
}
