#include "yaml/YamlNode.h"
#include "core/Fatal.h"
#include "yaml/YamlDocument.h"
#include <string>

zorynth::YamlNode::YamlNode(const YamlDocument &document, int index)
    : m_document(&document), m_index(index) {}

zorynth::YamlNodeKind zorynth::YamlNode::GetKind() const {
  switch (GetNode().type) {
  case YAML_SCALAR_NODE:
    return YamlNodeKind::Scalar;
  case YAML_SEQUENCE_NODE:
    return YamlNodeKind::Sequence;
  case YAML_MAPPING_NODE:
    return YamlNodeKind::Mapping;
  default:
    Fatal("YamlNode::GetKind: empty node");
  }
}

std::string_view zorynth::YamlNode::GetScalar() const {
  if (!IsScalar()) {
    Fail("expected a scalar");
  }
  const yaml_node_t &node = GetNode();
  return {reinterpret_cast<const char *>(node.data.scalar.value),
          node.data.scalar.length};
}

int zorynth::YamlNode::GetCount() const {
  const yaml_node_t &node = GetNode();
  if (node.type == YAML_SEQUENCE_NODE) {
    return static_cast<int>(node.data.sequence.items.top -
                            node.data.sequence.items.start);
  }
  if (node.type == YAML_MAPPING_NODE) {
    return static_cast<int>(node.data.mapping.pairs.top -
                            node.data.mapping.pairs.start);
  }
  Fail("expected a sequence or a mapping");
}

zorynth::YamlNode zorynth::YamlNode::GetItem(int index) const {
  if (!IsSequence()) {
    Fail("expected a sequence");
  }
  if (index < 0 || index >= GetCount()) {
    Fatal("YamlNode::GetItem: index out of range");
  }
  return {*m_document, GetNode().data.sequence.items.start[index]};
}

zorynth::YamlNode zorynth::YamlNode::GetKey(int index) const {
  return {*m_document, GetPair(index).key};
}

zorynth::YamlNode zorynth::YamlNode::GetValue(int index) const {
  return {*m_document, GetPair(index).value};
}

zorynth::YamlNode zorynth::YamlNode::Find(std::string_view key) const {
  if (!IsMapping()) {
    Fail("expected a mapping");
  }
  const int count = GetCount();
  for (int index = 0; index < count; index++) {
    if (GetKey(index).GetScalar() == key) {
      return GetValue(index);
    }
  }
  return {};
}

int zorynth::YamlNode::GetLine() const {
  return static_cast<int>(GetNode().start_mark.line) + 1;
}

int zorynth::YamlNode::GetColumn() const {
  return static_cast<int>(GetNode().start_mark.column) + 1;
}

const zorynth::YamlDocument &zorynth::YamlNode::GetDocument() const {
  if (!IsValid()) {
    Fatal("YamlNode::GetDocument: invalid node");
  }
  return *m_document;
}

void zorynth::YamlNode::Fail(std::string_view reason) const {
  Fatal(FormatError(reason));
}

std::string zorynth::YamlNode::FormatError(std::string_view reason) const {
  return std::string(GetDocument().GetPath()) + ":" +
         std::to_string(GetLine()) + ":" + std::to_string(GetColumn()) + ": " +
         std::string(reason);
}

const yaml_node_t &zorynth::YamlNode::GetNode() const {
  return GetDocument().GetNode(m_index);
}

const yaml_node_pair_t &zorynth::YamlNode::GetPair(int index) const {
  if (!IsMapping()) {
    Fail("expected a mapping");
  }
  if (index < 0 || index >= GetCount()) {
    Fatal("YamlNode::GetPair: index out of range");
  }
  return GetNode().data.mapping.pairs.start[index];
}
