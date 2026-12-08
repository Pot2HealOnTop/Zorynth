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
  bool TryLoad(std::string_view path);
  bool TryLoadText(std::string_view text);
  const std::string &GetError() const { return m_error; }

  bool IsLoaded() const { return m_isLoaded; }
  std::string_view GetPath() const { return m_path; }
  YamlNode GetRoot() const;

  void SetScalar(YamlNode scalar, std::string_view value);
  YamlNode SetScalarValue(YamlNode mapping, std::string_view key,
                          std::string_view value);
  YamlNode AddMapping(YamlNode mapping, std::string_view key);
  YamlNode AddSequence(YamlNode mapping, std::string_view key);
  YamlNode AppendScalar(YamlNode sequence, std::string_view value);
  void RemoveKey(YamlNode mapping, std::string_view key);
  void RenameKey(YamlNode mapping, std::string_view key,
                 std::string_view newKey);
  void RemoveItem(YamlNode sequence, int index);
  void Save(std::string_view path);
  bool TrySave(std::string_view path);

  std::string Format() const;
  std::string FormatInline(YamlNode node) const;
  bool SetValueFromText(YamlNode mapping, std::string_view key,
                        std::string_view text);
  bool SetItemFromText(YamlNode sequence, int index, std::string_view text);

private:
  friend class YamlNode;

  const yaml_node_t &GetNode(int index) const;
  int GetNodeCount() const;
  void Clear();
  bool Parse(yaml_parser_t &parser);
  bool CheckMappingKeys();
  bool CheckMappingKeys(YamlNode mapping);
  void SetParseError(const yaml_parser_t &parser);
  yaml_node_t &GetEditableNode(YamlNode node, yaml_node_type_t type);
  int AddScalarNode(std::string_view value);
  int AddCollectionNode(yaml_node_type_t type);
  void AddPair(YamlNode mapping, std::string_view key, int value);
  int FindPair(YamlNode mapping, std::string_view key) const;

  yaml_document_t m_document{};
  bool m_isLoaded = false;
  std::string m_path;
  std::string m_error;
};
} // namespace zorynth

#endif // __YAML_DOCUMENT
