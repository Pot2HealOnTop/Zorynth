#ifndef __FIELD_NAME_COLLECTOR
#define __FIELD_NAME_COLLECTOR

#include "core/FieldVisitor.h"
#include <string>
#include <string_view>

namespace zorynth {
class FieldNameCollector final : public FieldVisitor {
public:
  static constexpr int MaxFields = 64;
  static constexpr int MaxEnumValues = 32;
  static constexpr int MaxParts = 4;
  static constexpr int MaxDepth = 4;
  static constexpr std::string_view ObjectTypeKey = "type";

  explicit FieldNameCollector(AssetManager &assets) : m_assets(assets) {}

  using FieldVisitor::Field;

  void Field(std::string_view name, bool &) override;
  void Field(std::string_view name, int &) override { Add(name); }
  void Field(std::string_view name, float &) override { Add(name); }
  void Field(std::string_view name, sf::Vector2f &value) override;
  void Field(std::string_view name, sf::Vector2i &value) override;
  void Field(std::string_view name, sf::Angle &) override { Add(name); }
  void Field(std::string_view name, sf::Time &) override { Add(name); }
  void Field(std::string_view name, sf::Color &value) override;
  void Field(std::string_view name, sf::IntRect &value) override;
  void Field(std::string_view name, std::string &) override { Add(name); }
  void Field(std::string_view name, UICommandList &) override {
    m_isCommand[Add(name)] = true;
  }
  void Field(std::string_view name, std::unique_ptr<UICommandList> &) override {
    m_isCommand[Add(name)] = true;
  }
  void Field(std::string_view name, GlobalCommandList &) override { Add(name); }

  int GetCount() const { return m_count; }
  const std::string &GetName(int index) const;
  bool IsBindable(int index) const;
  bool IsReference(int index) const;
  bool IsCommand(int index) const;
  bool IsColor(int index) const;
  int GetListCapacity(int index) const;
  int GetPartCount(int index) const;
  const std::string_view *GetPartNames(int index) const;
  const std::string &GetDefaultPart(int index, int part) const;
  int GetEnumValueCount(int index) const;
  std::string_view GetEnumValue(int index, int value) const;
  int GetDepth(int index) const;
  bool IsObjectList(int index) const;
  bool IsObject(int index) const;
  std::string_view GetObjectType(int index) const;

protected:
  BindingFieldKind BindingField(std::string_view name, std::string &,
                                std::string &, std::string &,
                                DataSourceTypeId) override;
  FieldVisitor *BeginObject(std::string_view name, int &,
                            const std::string_view *, int) override;
  void EndObject() override;
  bool BeginObjectList(std::string_view name, int &, int) override {
    Add(name);
    return false;
  }
  FieldVisitor &BeginListItem(int) override { return *this; }
  FieldVisitor *BeginItemFields(std::string_view name, int capacity) override;
  FieldVisitor *BeginObjectFields(std::string_view name,
                                  const std::string_view *typeNames,
                                  int typeCount) override;
  void BeginObjectType(std::string_view typeName) override {
    m_objectType = typeName;
  }
  void EnumListField(std::string_view name, bool *,
                     const std::string_view *names, int count) override;
  void TimeListField(std::string_view name, sf::Time *, int capacity) override;
  bool ComponentField(std::string_view name, bool (*)(const Component &),
                      Handle<Component> &) override;
  void AssetField(std::string_view name, std::uint64_t &,
                  AssetTypeId) override {
    Add(name);
  }
  AssetManager &GetAssets() override { return m_assets; }
  void EnumField(std::string_view name, int &, const std::string_view *names,
                 int count) override;

private:
  int Add(std::string_view name, bool isBindable = false);
  void SetEnumValues(int index, const std::string_view *names, int count);
  void SetParts(int index, const std::string_view *names, int count);
  void SetDefaultParts(int index, const int *values);
  void SetDefaultParts(int index, const float *values);
  void EnterScope();

  AssetManager &m_assets;
  std::string m_names[MaxFields];
  bool m_isBindable[MaxFields]{};
  bool m_isReference[MaxFields]{};
  bool m_isCommand[MaxFields]{};
  bool m_isColor[MaxFields]{};
  int m_listCapacities[MaxFields]{};
  const std::string_view *m_partNames[MaxFields]{};
  int m_partCounts[MaxFields]{};
  std::string m_defaultParts[MaxFields][MaxParts];
  std::string_view m_enumValues[MaxFields][MaxEnumValues]{};
  int m_enumValueCounts[MaxFields]{};
  int m_depths[MaxFields]{};
  bool m_isObjectList[MaxFields]{};
  bool m_isObject[MaxFields]{};
  std::string_view m_objectTypes[MaxFields]{};
  int m_scopeStarts[MaxDepth]{};
  std::string_view m_scopeObjectTypes[MaxDepth]{};
  std::string_view m_objectType;
  int m_scopeStart = 0;
  int m_depth = 0;
  int m_count = 0;
};
} // namespace zorynth

#endif // __FIELD_NAME_COLLECTOR
