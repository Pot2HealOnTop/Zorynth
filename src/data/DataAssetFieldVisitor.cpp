#include "data/DataAssetFieldVisitor.h"
#include "core/Fatal.h"
#include "data/DataSourceValueType.h"

void zorynth::DataAssetFieldVisitor::Field(std::string_view name, bool &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name, int &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           float &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::Vector2f &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::Vector2i &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::Angle &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::Time &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::Color &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           sf::IntRect &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view name,
                                           std::string &value) {
  VisitField(name, value);
}

void zorynth::DataAssetFieldVisitor::Field(std::string_view, UICommandList &) {}

void zorynth::DataAssetFieldVisitor::Field(std::string_view,
                                           std::unique_ptr<UICommandList> &) {}

void zorynth::DataAssetFieldVisitor::Field(std::string_view,
                                           GlobalCommandList &) {}

zorynth::FieldVisitor::BindingFieldKind
zorynth::DataAssetFieldVisitor::BindingField(std::string_view, std::string &,
                                             std::string &, std::string &,
                                             DataSourceTypeId) {
  return BindingFieldKind::Absent;
}

zorynth::FieldVisitor *
zorynth::DataAssetFieldVisitor::BeginObject(std::string_view, int &,
                                            const std::string_view *, int) {
  return nullptr;
}

void zorynth::DataAssetFieldVisitor::EnumListField(std::string_view, bool *,
                                                   const std::string_view *,
                                                   int) {}

void zorynth::DataAssetFieldVisitor::TimeListField(std::string_view, sf::Time *,
                                                   int) {}

bool zorynth::DataAssetFieldVisitor::ComponentField(std::string_view,
                                                    bool (*)(const Component &),
                                                    Handle<Component> &) {
  return false;
}

void zorynth::DataAssetFieldVisitor::AssetField(std::string_view name,
                                                std::uint64_t &key,
                                                AssetTypeId type) {
  if (name == m_fieldName) {
    OnAssetField(key, type);
  }
}

zorynth::AssetManager &zorynth::DataAssetFieldVisitor::GetAssets() {
  Fatal("DataAssetFieldVisitor::GetAssets: a data asset field is only read");
}

void zorynth::DataAssetFieldVisitor::EnumField(std::string_view, int &,
                                               const std::string_view *, int) {}

void zorynth::DataAssetFieldTypeFinder::OnField(DataSourceTypeId valueType,
                                                const void *) {
  m_valueType = valueType;
}

void zorynth::DataAssetFieldTypeFinder::OnAssetField(std::uint64_t,
                                                     AssetTypeId assetType) {
  const DataSourceValueType *type =
      DataSourceValueType::FindByAssetType(assetType);
  m_valueType = type != nullptr ? type->GetValueType() : nullptr;
}
