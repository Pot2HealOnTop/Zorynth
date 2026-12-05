#ifndef __YAML_FIELD_READER
#define __YAML_FIELD_READER

#include "core/FieldVisitor.h"
#include "yaml/YamlNode.h"

namespace zorynth {
class YamlFieldReader final : public FieldVisitor {
public:
  static constexpr int MaxFields = 64;

  explicit YamlFieldReader(YamlNode fields);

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

  void CheckAllFieldsRead() const;

protected:
  void EnumField(std::string_view name, int &index,
                 const std::string_view *names, int count) override;

private:
  YamlNode Take(std::string_view name);

  YamlNode m_fields;
  bool m_isRead[MaxFields]{};
};
} // namespace zorynth

#endif // __YAML_FIELD_READER
