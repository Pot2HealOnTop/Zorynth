#include "yaml/YamlHierarchy.h"
#include "core/Fatal.h"
#include <filesystem>
#include <string>
#include <system_error>

namespace {
std::string_view GetAssetSuffix(std::string_view path) {
  const std::size_t nameStart = path.rfind('/');
  const std::string_view name =
      nameStart == std::string_view::npos ? path : path.substr(nameStart + 1);
  const std::size_t suffixStart = name.find('.');
  return suffixStart == std::string_view::npos ? std::string_view{}
                                               : name.substr(suffixStart);
}
} // namespace

void zorynth::YamlHierarchy::Load(std::string_view path) {
  m_count = 0;
  std::string nextPath(path);
  YamlNode parent;
  while (!nextPath.empty()) {
    if (m_count >= MaxDepth) {
      parent.Fail("inheritance is too deep (max " + std::to_string(MaxDepth) +
                  " files)");
    }
    YamlDocument &document = m_documents[m_count];
    document.Load(nextPath);
    m_count++;
    parent = FindParent(document);
    if (!parent.IsValid()) {
      return;
    }
    CheckParentPath(parent, document.GetPath());
    nextPath = parent.GetScalar();
  }
}

zorynth::YamlNode zorynth::YamlHierarchy::GetRoot(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("YamlHierarchy::GetRoot: index out of range");
  }
  return m_documents[m_count - 1 - index].GetRoot();
}

zorynth::YamlNode
zorynth::YamlHierarchy::FindParent(const YamlDocument &document) const {
  const YamlNode root = document.GetRoot();
  if (!root.IsValid()) {
    return {};
  }
  if (!root.IsMapping()) {
    root.Fail("expected a mapping at the root of the file");
  }
  return root.Find(ParentKey);
}

void zorynth::YamlHierarchy::CheckParentPath(YamlNode parent,
                                             std::string_view childPath) const {
  const std::string_view parentPath = parent.GetScalar();
  if (GetAssetSuffix(parentPath) != GetAssetSuffix(childPath)) {
    parent.Fail("parent '" + std::string(parentPath) +
                "' must have the same asset type as '" +
                std::string(childPath) + "'");
  }
  std::error_code error;
  if (!std::filesystem::is_regular_file(parentPath, error)) {
    parent.Fail("parent file '" + std::string(parentPath) + "' not found");
  }
  for (int index = 0; index < m_count; index++) {
    if (m_documents[index].GetPath() == parentPath) {
      parent.Fail("inheritance cycle through '" + std::string(parentPath) +
                  "'");
    }
  }
}
