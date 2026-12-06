#ifndef __UI_SOURCE_LIST
#define __UI_SOURCE_LIST

#include "data/DataSourceBase.h"
#include <string>
#include <string_view>

namespace zorynth {
class LocalDataSources;
class UIElement;

class UISourceList {
public:
  static constexpr int MaxSources = 256;

  void Clear() { m_count = 0; }
  void CollectDeclared(const UIElement &element);
  void CollectAccessible(const UIElement &element);

  int GetCount() const { return m_count; }
  const std::string &GetName(int index) const;
  DataSourceTypeId GetValueType(int index) const;
  std::string_view GetTypeName(int index) const;
  bool IsGlobal(int index) const;
  int Find(std::string_view name) const;

private:
  struct Source {
    std::string Name;
    DataSourceTypeId ValueType = nullptr;
    bool IsGlobal = false;
  };

  const Source &GetSource(int index) const;
  void AddLocal(const LocalDataSources &sources);
  void AddGlobals();
  void Add(std::string_view name, DataSourceTypeId valueType, bool isGlobal);

  Source m_sources[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __UI_SOURCE_LIST
