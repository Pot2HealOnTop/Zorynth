#include "yaml/YamlDocument.h"
#include "core/Fatal.h"
#include <SFML/System/FileInputStream.hpp>
#include <cstddef>
#include <filesystem>
#include <optional>

namespace {
int ReadFromStream(void *data, unsigned char *buffer, std::size_t size,
                   std::size_t *sizeRead) {
  sf::FileInputStream &stream = *static_cast<sf::FileInputStream *>(data);
  const std::optional<std::size_t> count = stream.read(buffer, size);
  if (!count.has_value()) {
    return 0;
  }
  *sizeRead = *count;
  return 1;
}
} // namespace

zorynth::YamlDocument::~YamlDocument() { Clear(); }

void zorynth::YamlDocument::Load(std::string_view path) {
  Clear();
  m_path = path;
  sf::FileInputStream stream;
  if (!stream.open(std::filesystem::path(path))) {
    Fatal("YamlDocument::Load: cannot open '" + m_path + "'");
  }
  yaml_parser_t parser;
  if (yaml_parser_initialize(&parser) == 0) {
    Fatal("YamlDocument::Load: cannot initialize the parser");
  }
  yaml_parser_set_input(&parser, ReadFromStream, &stream);
  Parse(parser);
  yaml_parser_delete(&parser);
  CheckMappingKeys();
}

zorynth::YamlNode zorynth::YamlDocument::GetRoot() const {
  if (!m_isLoaded || GetNodeCount() == 0) {
    return {};
  }
  return {*this, 1};
}

const yaml_node_t &zorynth::YamlDocument::GetNode(int index) const {
  if (!m_isLoaded || index < 1 || index > GetNodeCount()) {
    Fatal("YamlDocument::GetNode: invalid node index");
  }
  return m_document.nodes.start[index - 1];
}

int zorynth::YamlDocument::GetNodeCount() const {
  return static_cast<int>(m_document.nodes.top - m_document.nodes.start);
}

void zorynth::YamlDocument::Clear() {
  if (m_isLoaded) {
    yaml_document_delete(&m_document);
    m_isLoaded = false;
  }
  m_document = {};
}

void zorynth::YamlDocument::Parse(yaml_parser_t &parser) {
  if (yaml_parser_load(&parser, &m_document) == 0) {
    FailParse(parser);
  }
  m_isLoaded = true;

  yaml_document_t next{};
  if (yaml_parser_load(&parser, &next) == 0) {
    FailParse(parser);
  }
  const bool hasNext = yaml_document_get_root_node(&next) != nullptr;
  yaml_document_delete(&next);
  if (hasNext) {
    Fatal(m_path + ": only one document per file is allowed");
  }
}

void zorynth::YamlDocument::CheckMappingKeys() const {
  const int count = GetNodeCount();
  for (int index = 1; index <= count; index++) {
    const YamlNode node(*this, index);
    if (node.IsMapping()) {
      CheckMappingKeys(node);
    }
  }
}

void zorynth::YamlDocument::CheckMappingKeys(YamlNode mapping) const {
  const int count = mapping.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = mapping.GetKey(index);
    if (!key.IsScalar()) {
      key.Fail("mapping keys must be scalars");
    }
    for (int previous = 0; previous < index; previous++) {
      if (mapping.GetKey(previous).GetScalar() == key.GetScalar()) {
        key.Fail("duplicate key '" + std::string(key.GetScalar()) + "'");
      }
    }
  }
}

void zorynth::YamlDocument::FailParse(const yaml_parser_t &parser) const {
  const char *problem = parser.problem != nullptr ? parser.problem : "error";
  Fatal(m_path + ":" + std::to_string(parser.problem_mark.line + 1) + ":" +
        std::to_string(parser.problem_mark.column + 1) + ": " + problem);
}
