#ifndef __YAML_HIERARCHY
#define __YAML_HIERARCHY

#include "yaml/YamlDocument.h"
#include "yaml/YamlFieldReader.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;

class YamlHierarchy {
public:
  static constexpr int MaxDepth = 8;
  static constexpr std::string_view ParentKey = "parent";

  void Load(std::string_view path);

  int GetCount() const { return m_count; }
  YamlNode GetRoot(int index) const;

  template <typename T> void ReadFields(T &object, AssetManager &assets) const {
    for (int index = 0; index < m_count; index++) {
      YamlFieldReader reader(GetRoot(index), assets);
      reader.Skip(ParentKey);
      object.Describe(reader);
      reader.CheckAllFieldsRead();
    }
  }

private:
  YamlNode FindParent(const YamlDocument &document) const;
  void CheckParentPath(YamlNode parent, std::string_view childPath) const;

  YamlDocument m_documents[MaxDepth];
  int m_count = 0;
};
} // namespace zorynth

#endif // __YAML_HIERARCHY
