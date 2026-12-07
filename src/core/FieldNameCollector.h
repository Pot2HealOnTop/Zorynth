#ifndef __FIELD_NAME_COLLECTOR
#define __FIELD_NAME_COLLECTOR

#include "core/FieldVisitor.h"
#include <string>
#include <string_view>

namespace zorynth {
class FieldNameCollector final : public FieldVisitor {
public:
  static constexpr int MaxFields = 64;

  explicit FieldNameCollector(AssetManager &assets) : m_assets(assets) {}

  using FieldVisitor::Field;

  void Field(std::string_view name, bool &) override { Add(name); }
  void Field(std::string_view name, int &) override { Add(name); }
  void Field(std::string_view name, float &) override { Add(name); }
  void Field(std::string_view name, sf::Vector2f &) override { Add(name); }
  void Field(std::string_view name, sf::Vector2i &) override { Add(name); }
  void Field(std::string_view name, sf::Angle &) override { Add(name); }
  void Field(std::string_view name, sf::Time &) override { Add(name); }
  void Field(std::string_view name, sf::Color &) override { Add(name); }
  void Field(std::string_view name, sf::IntRect &) override { Add(name); }
  void Field(std::string_view name, std::string &) override { Add(name); }
  void Field(std::string_view name, UICommandList &) override { Add(name); }
  void Field(std::string_view name, std::unique_ptr<UICommandList> &) override {
    Add(name);
  }

  int GetCount() const { return m_count; }
  const std::string &GetName(int index) const;
  bool IsBindable(int index) const;

protected:
  BindingFieldKind BindingField(std::string_view name, std::string &,
                                std::string &, std::string &,
                                DataSourceTypeId) override;
  FieldVisitor *BeginObject(std::string_view name, int &,
                            const std::string_view *, int) override;
  void EndObject() override {}
  void EnumListField(std::string_view name, bool *, const std::string_view *,
                     int) override {
    Add(name);
  }
  void TimeListField(std::string_view name, sf::Time *, int) override {
    Add(name);
  }
  bool ComponentField(std::string_view name, bool (*)(const Component &),
                      Handle<Component> &) override;
  void AssetField(std::string_view name, std::uint64_t &,
                  AssetTypeId) override {
    Add(name);
  }
  AssetManager &GetAssets() override { return m_assets; }
  void EnumField(std::string_view name, int &, const std::string_view *,
                 int) override {
    Add(name);
  }

private:
  void Add(std::string_view name, bool isBindable = false);

  AssetManager &m_assets;
  std::string m_names[MaxFields];
  bool m_isBindable[MaxFields]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __FIELD_NAME_COLLECTOR
