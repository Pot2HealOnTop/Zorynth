#include "assets/EntityAsset.h"
#include "core/ComponentType.h"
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

void zorynth::EntityAsset::CheckLevel(YamlNode root) {
  if (!root.IsValid()) {
    return;
  }
  const int count = root.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = root.GetKey(index);
    const std::string_view name = key.GetScalar();
    if (name == ComponentsKey) {
      CheckComponents(root.GetValue(index));
    } else if (name != YamlHierarchy::ParentKey) {
      key.Fail("unknown key '" + std::string(name) + "', expected '" +
               std::string(YamlHierarchy::ParentKey) + "' or '" +
               std::string(ComponentsKey) + "'");
    }
  }
}

void zorynth::EntityAsset::CheckComponents(YamlNode components) {
  if (!components.IsMapping()) {
    components.Fail("expected a mapping of component types");
  }
  const int count = components.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = components.GetKey(index);
    if (ComponentRegistry::Find(key.GetScalar()) == nullptr) {
      key.Fail("unknown component type '" + std::string(key.GetScalar()) + "'");
    }
    if (!components.GetValue(index).IsMapping()) {
      components.GetValue(index).Fail(
          "expected a mapping of fields, write {} for none");
    }
  }
}
