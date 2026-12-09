#ifndef __YAML_FIELD_READER
#define __YAML_FIELD_READER

#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "yaml/YamlNode.h"
#include <memory>

namespace zorynth {
class EntityDirectory;
class IDataSourceScope;
class UILayout;
struct GlobalCommandParam;
struct UICommandParam;

class YamlFieldReader final : public FieldVisitor, private FatalContext {
public:
  static constexpr int MaxFields = 64;

  static constexpr std::string_view SelfReference = "self";

  YamlFieldReader(YamlNode fields, AssetManager &assets,
                  Handle<Entity> entity = {},
                  const EntityDirectory *directory = nullptr);

  struct SingleValue {};

  YamlFieldReader(SingleValue, YamlNode value, AssetManager &assets);

  using FieldVisitor::Field;
  void Field(std::string_view name, bool &value) override;
  void Field(std::string_view name, int &value) override;
  void Field(std::string_view name, float &value) override;
  void Field(std::string_view name, sf::Vector2f &value) override;
  void Field(std::string_view name, sf::Vector2i &value) override;
  void Field(std::string_view name, sf::Angle &value) override;
  void Field(std::string_view name, sf::Time &value) override;
  void Field(std::string_view name, sf::Color &value) override;
  void Field(std::string_view name, sf::IntRect &value) override;
  void Field(std::string_view name, std::string &value) override;
  void Field(std::string_view name, UICommandList &value) override;
  void Field(std::string_view name,
             std::unique_ptr<UICommandList> &value) override;
  void Field(std::string_view name, GlobalCommandList &value) override;

  void SetDataSourceScope(const IDataSourceScope *scope) {
    m_dataSourceScope = scope;
  }
  void SetUILayout(const UILayout *layout) { m_uiLayout = layout; }

  void Skip(std::string_view name) { Take(name); }
  void CheckAllFieldsRead();

protected:
  BindingFieldKind BindingField(std::string_view name, std::string &sourceName,
                                std::string &fieldName, std::string &filterName,
                                DataSourceTypeId valueType) override;
  FieldVisitor *BeginObject(std::string_view name, int &typeIndex,
                            const std::string_view *typeNames,
                            int typeCount) override;
  void EndObject() override;
  FieldVisitor *BeginBindingEditorValue() override;
  void EnumListField(std::string_view name, bool *isSet,
                     const std::string_view *names, int count) override;
  bool BeginObjectList(std::string_view name, int &count,
                       int capacity) override;
  FieldVisitor &BeginListItem(int index) override;
  void TimeListField(std::string_view name, sf::Time *values,
                     int capacity) override;
  bool ComponentField(std::string_view name,
                      bool (*isInstance)(const Component &component),
                      Handle<Component> &component) override;
  void AssetField(std::string_view name, std::uint64_t &key,
                  AssetTypeId type) override;
  AssetManager &GetAssets() override { return m_assets; }
  void EnumField(std::string_view name, int &index,
                 const std::string_view *names, int count) override;

private:
  YamlNode Take(std::string_view name);
  Handle<Entity> FindReferencedEntity(YamlNode reference) const;
  void ReadCommandCall(YamlNode call, UICommandList &list);
  void ReadCommandParam(YamlNode param, const UICommandParam &expected,
                        UICommandList &list);
  void ReadGlobalCommandCall(YamlNode call, GlobalCommandList &list);
  void ReadGlobalCommandParam(YamlNode param,
                              const GlobalCommandParam &expected,
                              GlobalCommandList &list);
  void CheckElementName(YamlNode name) const;
  void ReadPassedSources(YamlNode sources, UICommandList &list) const;
  void PrintContext() const override;

  YamlNode m_fields;
  std::string_view m_lastFieldName;
  YamlNode m_lastField;
  AssetManager &m_assets;
  Handle<Entity> m_entity;
  const EntityDirectory *m_directory = nullptr;
  const IDataSourceScope *m_dataSourceScope = nullptr;
  const UILayout *m_uiLayout = nullptr;
  std::unique_ptr<YamlFieldReader> m_object;
  YamlNode m_bindingEditorValue;
  std::unique_ptr<YamlFieldReader> m_bindingEditorValueReader;
  YamlNode m_list;
  bool m_isSingleValue = false;
  bool m_isRead[MaxFields]{};
};
} // namespace zorynth

#endif // __YAML_FIELD_READER
