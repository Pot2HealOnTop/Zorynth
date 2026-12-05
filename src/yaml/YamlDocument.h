#ifndef __YAML_DOCUMENT
#define __YAML_DOCUMENT

#include "yaml/YamlNode.h"
#include <string>
#include <string_view>
#include <yaml.h>

namespace zorynth {
class YamlDocument {
public:
  YamlDocument() = default;
  YamlDocument(const YamlDocument &) = delete;
  YamlDocument(YamlDocument &&) = delete;
  YamlDocument &operator=(const YamlDocument &) = delete;
  YamlDocument &operator=(YamlDocument &&) = delete;
  ~YamlDocument();

  void Load(std::string_view path);

  bool IsLoaded() const { return m_isLoaded; }
  std::string_view GetPath() const { return m_path; }
  YamlNode GetRoot() const;

private:
  friend class YamlNode;

  const yaml_node_t &GetNode(int index) const;
  int GetNodeCount() const;
  void Clear();
  void Parse(yaml_parser_t &parser);
  void CheckMappingKeys() const;
  void CheckMappingKeys(YamlNode mapping) const;
  [[noreturn]] void FailParse(const yaml_parser_t &parser) const;

  yaml_document_t m_document{};
  bool m_isLoaded = false;
  std::string m_path;
};
} // namespace zorynth

#endif // __YAML_DOCUMENT
