#ifndef __YAML_NODE
#define __YAML_NODE

#include <string>
#include <string_view>
#include <yaml.h>

namespace zorynth {
class YamlDocument;

enum class YamlNodeKind { Scalar, Sequence, Mapping };

class YamlNode {
public:
  YamlNode() = default;

  bool IsValid() const { return m_document != nullptr; }
  bool operator==(const YamlNode &) const = default;
  YamlNodeKind GetKind() const;
  bool IsScalar() const { return GetKind() == YamlNodeKind::Scalar; }
  bool IsSequence() const { return GetKind() == YamlNodeKind::Sequence; }
  bool IsMapping() const { return GetKind() == YamlNodeKind::Mapping; }

  std::string_view GetScalar() const;
  int GetCount() const;
  YamlNode GetItem(int index) const;
  YamlNode GetKey(int index) const;
  YamlNode GetValue(int index) const;
  YamlNode Find(std::string_view key) const;

  int GetLine() const;
  int GetColumn() const;
  const YamlDocument &GetDocument() const;

  [[noreturn]] void Fail(std::string_view reason) const;
  std::string FormatError(std::string_view reason) const;

private:
  friend class YamlDocument;

  YamlNode(const YamlDocument &document, int index);

  const yaml_node_t &GetNode() const;
  const yaml_node_pair_t &GetPair(int index) const;

  const YamlDocument *m_document = nullptr;
  int m_index = 0;
};
} // namespace zorynth

#endif // __YAML_NODE
