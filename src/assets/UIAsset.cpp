#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include <filesystem>
#include <string>
#include <system_error>

namespace {
struct LoadingUIAssets {
  std::string_view Paths[zorynth::UIAsset::MaxNestingDepth];
  int Count = 0;
};

LoadingUIAssets &GetLoadingUIAssets() {
  static LoadingUIAssets loading;
  return loading;
}
} // namespace

bool zorynth::UIAsset::Load(std::string_view path, AssetManager &assets) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  LoadingUIAssets &loading = GetLoadingUIAssets();
  if (loading.Count >= MaxNestingDepth) {
    Fatal("UIAsset::Load: ui assets are nested too deeply (max " +
          std::to_string(MaxNestingDepth) + ") at '" + std::string(path) + "'");
  }
  loading.Paths[loading.Count] = path;
  loading.Count++;
  m_hierarchy.Load(path);
  AddLevelsTo(m_layout, assets);
  m_layout.BuildInstances(assets);
  loading.Count--;
  return true;
}

void zorynth::UIAsset::AddLevelsTo(UILayout &layout,
                                   AssetManager &assets) const {
  for (int level = 0; level < m_hierarchy.GetCount(); level++) {
    const YamlNode root = m_hierarchy.GetRoot(level);
    if (root.IsValid()) {
      layout.AddRoot(root, level, assets);
    }
  }
}

bool zorynth::UIAsset::IsLoading(std::string_view path) {
  const LoadingUIAssets &loading = GetLoadingUIAssets();
  for (int index = 0; index < loading.Count; index++) {
    if (loading.Paths[index] == path) {
      return true;
    }
  }
  return false;
}
