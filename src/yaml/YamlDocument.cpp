#include "yaml/YamlDocument.h"
#include "core/Fatal.h"
#include <SFML/System/FileInputStream.hpp>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

int WriteToFile(void *data, unsigned char *buffer, std::size_t size) {
  std::FILE *file = static_cast<std::FILE *>(data);
  return std::fwrite(buffer, 1, size, file) == size ? 1 : 0;
}

yaml_char_t *CopyText(std::string_view text) {
  auto *copy = static_cast<yaml_char_t *>(std::malloc(text.size() + 1));
  if (copy == nullptr) {
    zorynth::Fatal("YamlDocument: out of memory");
  }
  std::memcpy(copy, text.data(), text.size());
  copy[text.size()] = '\0';
  return copy;
}

std::string_view ScalarText(const yaml_node_t &node) {
  return {reinterpret_cast<const char *>(node.data.scalar.value),
          node.data.scalar.length};
}

int WriteToString(void *data, unsigned char *buffer, std::size_t size) {
  static_cast<std::string *>(data)->append(reinterpret_cast<char *>(buffer),
                                           size);
  return 1;
}

yaml_sequence_style_t ChooseSequenceStyle(const yaml_node_t &node,
                                          bool isFlow) {
  return isFlow ? YAML_FLOW_SEQUENCE_STYLE : node.data.sequence.style;
}

yaml_mapping_style_t ChooseMappingStyle(const yaml_node_t &node, bool isFlow) {
  return isFlow ? YAML_FLOW_MAPPING_STYLE : node.data.mapping.style;
}

void InitializeCopy(yaml_document_t &copy) {
  if (yaml_document_initialize(&copy, nullptr, nullptr, nullptr, 1, 1) == 0) {
    zorynth::Fatal("YamlDocument: cannot initialize the document");
  }
}

int CopyNode(const yaml_document_t &source, int index, yaml_document_t &target,
             bool isFlow) {
  const yaml_node_t &node = source.nodes.start[index - 1];
  if (node.type == YAML_SCALAR_NODE) {
    const std::string_view text = ScalarText(node);
    return yaml_document_add_scalar(
        &target, node.tag, reinterpret_cast<const yaml_char_t *>(text.data()),
        static_cast<int>(text.size()), node.data.scalar.style);
  }
  if (node.type == YAML_SEQUENCE_NODE) {
    const int added = yaml_document_add_sequence(
        &target, node.tag, ChooseSequenceStyle(node, isFlow));
    const int count = static_cast<int>(node.data.sequence.items.top -
                                       node.data.sequence.items.start);
    for (int item = 0; item < count; item++) {
      const int child = CopyNode(source, node.data.sequence.items.start[item],
                                 target, isFlow);
      yaml_document_append_sequence_item(&target, added, child);
    }
    return added;
  }
  const int added = yaml_document_add_mapping(&target, node.tag,
                                              ChooseMappingStyle(node, isFlow));
  const int count = static_cast<int>(node.data.mapping.pairs.top -
                                     node.data.mapping.pairs.start);
  for (int pair = 0; pair < count; pair++) {
    const yaml_node_pair_t &entry = node.data.mapping.pairs.start[pair];
    const int key = CopyNode(source, entry.key, target, isFlow);
    const int value = CopyNode(source, entry.value, target, isFlow);
    yaml_document_append_mapping_pair(&target, added, key, value);
  }
  return added;
}

bool Emit(yaml_document_t &document, yaml_write_handler_t *write, void *data) {
  yaml_emitter_t emitter;
  if (yaml_emitter_initialize(&emitter) == 0) {
    zorynth::Fatal("YamlDocument: cannot initialize the emitter");
  }
  yaml_emitter_set_output(&emitter, write, data);
  yaml_emitter_set_unicode(&emitter, 1);
  yaml_emitter_set_width(&emitter, -1);
  const bool isWritten = yaml_emitter_open(&emitter) != 0 &&
                         yaml_emitter_dump(&emitter, &document) != 0 &&
                         yaml_emitter_close(&emitter) != 0;
  yaml_emitter_delete(&emitter);
  return isWritten;
}

void TrimEmittedText(std::string &text) {
  constexpr std::string_view DocumentEnd = "\n...";
  while (!text.empty() && text.back() == '\n') {
    text.pop_back();
  }
  if (text.ends_with(DocumentEnd)) {
    text.resize(text.size() - DocumentEnd.size());
  }
}

bool ParseText(std::string_view text, yaml_document_t &document) {
  yaml_parser_t parser;
  if (yaml_parser_initialize(&parser) == 0) {
    zorynth::Fatal("YamlDocument: cannot initialize the parser");
  }
  yaml_parser_set_input_string(
      &parser, reinterpret_cast<const unsigned char *>(text.data()),
      text.size());
  const bool isLoaded = yaml_parser_load(&parser, &document) != 0;
  bool isValid = isLoaded && yaml_document_get_root_node(&document) != nullptr;
  if (isValid) {
    yaml_document_t next{};
    if (yaml_parser_load(&parser, &next) == 0) {
      isValid = false;
    } else {
      isValid = yaml_document_get_root_node(&next) == nullptr;
      yaml_document_delete(&next);
    }
  }
  if (isLoaded && !isValid) {
    yaml_document_delete(&document);
  }
  yaml_parser_delete(&parser);
  return isValid;
}
} // namespace

zorynth::YamlDocument::~YamlDocument() { Clear(); }

void zorynth::YamlDocument::Load(std::string_view path) {
  if (!TryLoad(path)) {
    Fatal(m_error);
  }
}

bool zorynth::YamlDocument::TryLoad(std::string_view path) {
  Clear();
  m_path = path;
  m_error.clear();
  sf::FileInputStream stream;
  if (!stream.open(std::filesystem::path(path))) {
    m_error = "YamlDocument::Load: cannot open '" + m_path + "'";
    return false;
  }
  yaml_parser_t parser;
  if (yaml_parser_initialize(&parser) == 0) {
    Fatal("YamlDocument::Load: cannot initialize the parser");
  }
  yaml_parser_set_input(&parser, ReadFromStream, &stream);
  const bool isParsed = Parse(parser);
  yaml_parser_delete(&parser);
  if (!isParsed || !CheckMappingKeys()) {
    Clear();
    return false;
  }
  return true;
}

bool zorynth::YamlDocument::TryLoadText(std::string_view text) {
  Clear();
  m_error.clear();
  yaml_parser_t parser;
  if (yaml_parser_initialize(&parser) == 0) {
    Fatal("YamlDocument::TryLoadText: cannot initialize the parser");
  }
  yaml_parser_set_input_string(
      &parser, reinterpret_cast<const unsigned char *>(text.data()),
      text.size());
  const bool isParsed = Parse(parser);
  yaml_parser_delete(&parser);
  if (!isParsed || !CheckMappingKeys()) {
    Clear();
    return false;
  }
  return true;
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

bool zorynth::YamlDocument::Parse(yaml_parser_t &parser) {
  if (yaml_parser_load(&parser, &m_document) == 0) {
    SetParseError(parser);
    return false;
  }
  m_isLoaded = true;

  yaml_document_t next{};
  if (yaml_parser_load(&parser, &next) == 0) {
    SetParseError(parser);
    return false;
  }
  const bool hasNext = yaml_document_get_root_node(&next) != nullptr;
  yaml_document_delete(&next);
  if (hasNext) {
    m_error = m_path + ": only one document per file is allowed";
    return false;
  }
  return true;
}

bool zorynth::YamlDocument::CheckMappingKeys() {
  const int count = GetNodeCount();
  for (int index = 1; index <= count; index++) {
    const YamlNode node(*this, index);
    if (node.IsMapping() && !CheckMappingKeys(node)) {
      return false;
    }
  }
  return true;
}

bool zorynth::YamlDocument::CheckMappingKeys(YamlNode mapping) {
  const int count = mapping.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode key = mapping.GetKey(index);
    if (!key.IsScalar()) {
      m_error = key.FormatError("mapping keys must be scalars");
      return false;
    }
    for (int previous = 0; previous < index; previous++) {
      if (mapping.GetKey(previous).GetScalar() == key.GetScalar()) {
        m_error = key.FormatError("duplicate key '" +
                                  std::string(key.GetScalar()) + "'");
        return false;
      }
    }
  }
  return true;
}

void zorynth::YamlDocument::SetParseError(const yaml_parser_t &parser) {
  const char *problem = parser.problem != nullptr ? parser.problem : "error";
  m_error = m_path + ":" + std::to_string(parser.problem_mark.line + 1) + ":" +
            std::to_string(parser.problem_mark.column + 1) + ": " + problem;
}

void zorynth::YamlDocument::SetScalar(YamlNode scalar, std::string_view value) {
  yaml_node_t &node = GetEditableNode(scalar, YAML_SCALAR_NODE);
  std::free(node.data.scalar.value);
  node.data.scalar.value = CopyText(value);
  node.data.scalar.length = value.size();
  node.data.scalar.style = YAML_ANY_SCALAR_STYLE;
}

zorynth::YamlNode
zorynth::YamlDocument::SetScalarValue(YamlNode mapping, std::string_view key,
                                      std::string_view value) {
  GetEditableNode(mapping, YAML_MAPPING_NODE);
  const YamlNode existing = mapping.Find(key);
  if (existing.IsValid() && existing.IsScalar()) {
    SetScalar(existing, value);
    return existing;
  }
  RemoveKey(mapping, key);
  const int scalar = AddScalarNode(value);
  AddPair(mapping, key, scalar);
  return {*this, scalar};
}

zorynth::YamlNode zorynth::YamlDocument::AddMapping(YamlNode mapping,
                                                    std::string_view key) {
  GetEditableNode(mapping, YAML_MAPPING_NODE);
  RemoveKey(mapping, key);
  const int added = AddCollectionNode(YAML_MAPPING_NODE);
  AddPair(mapping, key, added);
  return {*this, added};
}

zorynth::YamlNode zorynth::YamlDocument::AddSequence(YamlNode mapping,
                                                     std::string_view key) {
  GetEditableNode(mapping, YAML_MAPPING_NODE);
  RemoveKey(mapping, key);
  const int added = AddCollectionNode(YAML_SEQUENCE_NODE);
  AddPair(mapping, key, added);
  return {*this, added};
}

zorynth::YamlNode zorynth::YamlDocument::AppendScalar(YamlNode sequence,
                                                      std::string_view value) {
  GetEditableNode(sequence, YAML_SEQUENCE_NODE);
  const int scalar = AddScalarNode(value);
  if (yaml_document_append_sequence_item(&m_document, sequence.m_index,
                                         scalar) == 0) {
    Fatal("YamlDocument::AppendScalar: cannot append the item");
  }
  return {*this, scalar};
}

void zorynth::YamlDocument::RenameKey(YamlNode mapping, std::string_view key,
                                      std::string_view newKey) {
  GetEditableNode(mapping, YAML_MAPPING_NODE);
  const int index = FindPair(mapping, key);
  if (index < 0) {
    Fatal("YamlDocument::RenameKey: unknown key '" + std::string(key) + "'");
  }
  if (FindPair(mapping, newKey) >= 0) {
    Fatal("YamlDocument::RenameKey: key '" + std::string(newKey) +
          "' already exists");
  }
  SetScalar(mapping.GetKey(index), newKey);
}

void zorynth::YamlDocument::RemoveKey(YamlNode mapping, std::string_view key) {
  yaml_node_t &node = GetEditableNode(mapping, YAML_MAPPING_NODE);
  const int index = FindPair(mapping, key);
  if (index < 0) {
    return;
  }
  yaml_node_pair_t *pairs = node.data.mapping.pairs.start;
  const int count = mapping.GetCount();
  for (int next = index + 1; next < count; next++) {
    pairs[next - 1] = pairs[next];
  }
  node.data.mapping.pairs.top--;
}

void zorynth::YamlDocument::RemoveItem(YamlNode sequence, int index) {
  yaml_node_t &node = GetEditableNode(sequence, YAML_SEQUENCE_NODE);
  const int count = sequence.GetCount();
  if (index < 0 || index >= count) {
    Fatal("YamlDocument::RemoveItem: index out of range");
  }
  yaml_node_item_t *items = node.data.sequence.items.start;
  for (int next = index + 1; next < count; next++) {
    items[next - 1] = items[next];
  }
  node.data.sequence.items.top--;
}

void zorynth::YamlDocument::Save(std::string_view path) {
  if (!TrySave(path)) {
    Fatal(m_error);
  }
}

bool zorynth::YamlDocument::TrySave(std::string_view path) {
  const std::string pathText(path);
  if (!m_isLoaded || GetNodeCount() == 0) {
    m_error = "YamlDocument::Save: nothing to save to '" + pathText + "'";
    return false;
  }
  std::FILE *file = std::fopen(pathText.c_str(), "wb");
  if (file == nullptr) {
    m_error = "YamlDocument::Save: cannot open '" + pathText + "'";
    return false;
  }
  yaml_document_t copy{};
  InitializeCopy(copy);
  CopyNode(m_document, 1, copy, false);
  const bool isWritten = Emit(copy, WriteToFile, file);
  const bool isClosed = std::fclose(file) == 0;
  if (!isWritten || !isClosed) {
    m_error = "YamlDocument::Save: cannot write '" + pathText + "'";
    return false;
  }
  m_error.clear();
  return true;
}

yaml_node_t &zorynth::YamlDocument::GetEditableNode(YamlNode node,
                                                    yaml_node_type_t type) {
  if (!node.IsValid() || node.m_document != this) {
    Fatal("YamlDocument: the node is not in this document");
  }
  yaml_node_t &editable = m_document.nodes.start[node.m_index - 1];
  if (editable.type != type) {
    node.Fail("this node cannot be edited this way");
  }
  return editable;
}

int zorynth::YamlDocument::AddScalarNode(std::string_view value) {
  const int index = yaml_document_add_scalar(
      &m_document, nullptr, reinterpret_cast<const yaml_char_t *>(value.data()),
      static_cast<int>(value.size()), YAML_ANY_SCALAR_STYLE);
  if (index == 0) {
    Fatal("YamlDocument: cannot add a scalar");
  }
  return index;
}

int zorynth::YamlDocument::AddCollectionNode(yaml_node_type_t type) {
  const int index = type == YAML_MAPPING_NODE
                        ? yaml_document_add_mapping(&m_document, nullptr,
                                                    YAML_BLOCK_MAPPING_STYLE)
                        : yaml_document_add_sequence(&m_document, nullptr,
                                                     YAML_FLOW_SEQUENCE_STYLE);
  if (index == 0) {
    Fatal("YamlDocument: cannot add a node");
  }
  return index;
}

void zorynth::YamlDocument::AddPair(YamlNode mapping, std::string_view key,
                                    int value) {
  const int keyIndex = AddScalarNode(key);
  if (yaml_document_append_mapping_pair(&m_document, mapping.m_index, keyIndex,
                                        value) == 0) {
    Fatal("YamlDocument: cannot add the key '" + std::string(key) + "'");
  }
}

int zorynth::YamlDocument::FindPair(YamlNode mapping,
                                    std::string_view key) const {
  const int count = mapping.GetCount();
  for (int index = 0; index < count; index++) {
    if (mapping.GetKey(index).GetScalar() == key) {
      return index;
    }
  }
  return -1;
}

std::string zorynth::YamlDocument::Format() const {
  if (!m_isLoaded || GetNodeCount() == 0) {
    return {};
  }
  yaml_document_t copy{};
  InitializeCopy(copy);
  CopyNode(m_document, 1, copy, false);
  std::string text;
  if (!Emit(copy, WriteToString, &text)) {
    Fatal("YamlDocument::Format: cannot format the document");
  }
  return text;
}

std::string zorynth::YamlDocument::FormatInline(YamlNode node) const {
  if (!node.IsValid() || node.m_document != this) {
    Fatal("YamlDocument::FormatInline: the node is not in this document");
  }
  yaml_document_t copy{};
  InitializeCopy(copy);
  CopyNode(m_document, node.m_index, copy, true);
  std::string text;
  if (!Emit(copy, WriteToString, &text)) {
    Fatal("YamlDocument::FormatInline: cannot format the node");
  }
  TrimEmittedText(text);
  return text;
}

bool zorynth::YamlDocument::SetValueFromText(YamlNode mapping,
                                             std::string_view key,
                                             std::string_view text) {
  GetEditableNode(mapping, YAML_MAPPING_NODE);
  yaml_document_t parsed{};
  if (!ParseText(text, parsed)) {
    return false;
  }
  const int value = CopyNode(parsed, 1, m_document, true);
  yaml_document_delete(&parsed);
  if (value == 0) {
    Fatal("YamlDocument::SetValueFromText: cannot copy the value");
  }
  const int pairIndex = FindPair(mapping, key);
  if (pairIndex >= 0) {
    yaml_node_t &node = GetEditableNode(mapping, YAML_MAPPING_NODE);
    node.data.mapping.pairs.start[pairIndex].value = value;
  } else {
    AddPair(mapping, key, value);
  }
  return true;
}

bool zorynth::YamlDocument::SetItemFromText(YamlNode sequence, int index,
                                            std::string_view text) {
  if (index < 0 || index >= sequence.GetCount()) {
    Fatal("YamlDocument::SetItemFromText: index out of range");
  }
  GetEditableNode(sequence, YAML_SEQUENCE_NODE);
  yaml_document_t parsed{};
  if (!ParseText(text, parsed)) {
    return false;
  }
  const int value = CopyNode(parsed, 1, m_document, true);
  yaml_document_delete(&parsed);
  if (value == 0) {
    Fatal("YamlDocument::SetItemFromText: cannot copy the value");
  }
  yaml_node_t &node = GetEditableNode(sequence, YAML_SEQUENCE_NODE);
  node.data.sequence.items.start[index] = value;
  return true;
}
