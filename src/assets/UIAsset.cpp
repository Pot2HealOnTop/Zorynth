#include "assets/UIAsset.h"
#include "assets/AssetDeclaration.h"
#include "core/Handle.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"
#include "data/DataSourceValueType.h"
#include "data/LocalDataSources.h"
#include "ui/UIElementType.h"
#include "yaml/YamlFieldReader.h"
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

namespace {
std::string Quote(std::string_view text) {
  return "'" + std::string(text) + "'";
}

zorynth::DataSourceTypeId FindSourceType(const zorynth::UIElement &element,
                                         std::string_view name) {
  const zorynth::DataSourceTypeId local = element.FindLocalType(name);
  if (local != nullptr) {
    return local;
  }
  const zorynth::DataSourceDeclaration *declaration =
      zorynth::DataSourceDeclaration::Find(name);
  return declaration != nullptr ? declaration->GetValueType() : nullptr;
}
} // namespace

bool zorynth::UIAsset::Load(std::string_view path, AssetManager &) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_hierarchy.Load(path);
  for (int level = 0; level < m_hierarchy.GetCount(); level++) {
    const YamlNode root = m_hierarchy.GetRoot(level);
    if (!root.IsValid()) {
      continue;
    }
    CheckElement(root, true);
    const YamlNode children = root.Find(ChildrenKey);
    if (children.IsValid()) {
      CollectChildren(children);
    }
  }
  return true;
}

void zorynth::UIAsset::ApplyTo(UIElement &element, AssetManager &assets) const {
  for (int level = 0; level < m_hierarchy.GetCount(); level++) {
    const YamlNode root = m_hierarchy.GetRoot(level);
    if (!root.IsValid()) {
      continue;
    }
    ApplyFields(element, root, assets);
    const YamlNode children = root.Find(ChildrenKey);
    if (children.IsValid()) {
      AddChildren(element, children, assets);
    }
  }
}

void zorynth::UIAsset::CheckElement(YamlNode description, bool isRoot) {
  if (!description.IsMapping()) {
    description.Fail("expected a mapping describing the element");
  }
  const YamlNode type = description.Find(TypeKey);
  if (isRoot && type.IsValid()) {
    type.Fail("the root of a ui asset has no " + Quote(TypeKey) +
              ", it describes the element the asset is applied to");
  }
  if (!isRoot && !type.IsValid()) {
    description.Fail("missing " + Quote(TypeKey) + " key");
  }
  const YamlNode parent = description.Find(YamlHierarchy::ParentKey);
  if (!isRoot && parent.IsValid()) {
    parent.Fail("only the root of a ui asset has a " +
                Quote(YamlHierarchy::ParentKey));
  }
  if (type.IsValid() && UIElementRegistry::Find(type.GetScalar()) == nullptr) {
    type.Fail("unknown ui element type " + Quote(type.GetScalar()));
  }
  const YamlNode children = description.Find(ChildrenKey);
  if (!children.IsValid()) {
    return;
  }
  if (!children.IsMapping()) {
    children.Fail("expected a mapping of element ids");
  }
  if (children.GetCount() > static_cast<int>(UIElement::MaxChildren)) {
    children.Fail("too many children (max " +
                  std::to_string(UIElement::MaxChildren) + ")");
  }
}

void zorynth::UIAsset::CollectChildren(YamlNode children) {
  const int count = children.GetCount();
  for (int index = 0; index < count; index++) {
    AddId(children.GetKey(index));
    const YamlNode description = children.GetValue(index);
    CheckElement(description, false);
    const YamlNode grandChildren = description.Find(ChildrenKey);
    if (grandChildren.IsValid()) {
      CollectChildren(grandChildren);
    }
  }
}

void zorynth::UIAsset::AddId(YamlNode id) {
  if (!IsValidAssetName(id.GetScalar())) {
    id.Fail("element id must be lowercase letters, digits or '_'");
  }
  if (HasId(id.GetScalar())) {
    id.Fail("element id " + Quote(id.GetScalar()) +
            " is already used in this ui asset");
  }
  if (m_idCount >= MaxElements) {
    id.Fail("too many elements (max " + std::to_string(MaxElements) + ")");
  }
  m_ids[m_idCount] = id;
  m_idCount++;
}

bool zorynth::UIAsset::HasId(std::string_view id) const {
  for (int index = 0; index < m_idCount; index++) {
    if (m_ids[index].GetScalar() == id) {
      return true;
    }
  }
  return false;
}

void zorynth::UIAsset::AddSources(UIElement &element, YamlNode sources,
                                  AssetManager &assets) {
  if (!sources.IsMapping()) {
    sources.Fail("expected a mapping of data source names");
  }
  const int count = sources.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode name = sources.GetKey(index);
    const YamlNode description = sources.GetValue(index);
    if (!DataSourceDeclaration::IsValidName(name.GetScalar())) {
      name.Fail("data source name must be lowercase letters, digits, '_' "
                "or '.'");
    }
    if (element.GetLocalSources().FindType(name.GetScalar()) != nullptr) {
      name.Fail("data source " + Quote(name.GetScalar()) +
                " is already declared on this element");
    }
    if (!description.IsMapping()) {
      description.Fail("expected a mapping describing the data source");
    }
    if (description.Find(SourceFilterKey).IsValid()) {
      AddFilteredSource(element, name, description);
    } else if (description.Find(TypeKey).IsValid()) {
      AddValueSource(element, name, description, assets);
    } else {
      description.Fail("expected a " + Quote(TypeKey) + " or a " +
                       Quote(SourceFilterKey) + " key");
    }
  }
}

void zorynth::UIAsset::AddValueSource(UIElement &element, YamlNode name,
                                      YamlNode description,
                                      AssetManager &assets) {
  const YamlNode typeName = description.Find(TypeKey);
  const DataSourceValueType *type =
      DataSourceValueType::Find(typeName.GetScalar());
  if (type == nullptr) {
    typeName.Fail("unknown data source value type " +
                  Quote(typeName.GetScalar()));
  }
  YamlFieldReader reader(description, assets);
  reader.Skip(TypeKey);
  std::unique_ptr<DataSourceBase> source =
      type->CreateValue(reader, SourceValueKey);
  reader.CheckAllFieldsRead();
  element.GetLocalSources().AddValue(name.GetScalar(), std::move(source));
}

void zorynth::UIAsset::AddFilteredSource(UIElement &element, YamlNode name,
                                         YamlNode description) {
  const int keyCount = description.GetCount();
  for (int index = 0; index < keyCount; index++) {
    const YamlNode key = description.GetKey(index);
    if (key.GetScalar() != SourceFilterKey &&
        key.GetScalar() != SourceParamsKey) {
      key.Fail("unknown key " + Quote(key.GetScalar()) + ", expected " +
               Quote(SourceFilterKey) + " or " + Quote(SourceParamsKey));
    }
  }
  const YamlNode filterName = description.Find(SourceFilterKey);
  const DataSourceFilter *filter =
      DataSourceFilter::Find(filterName.GetScalar());
  if (filter == nullptr) {
    filterName.Fail("unknown filter " + Quote(filterName.GetScalar()));
  }
  const YamlNode params = description.Find(SourceParamsKey);
  if (!params.IsValid() || !params.IsSequence()) {
    description.Fail("expected a " + Quote(SourceParamsKey) +
                     " sequence of data source names");
  }
  const int paramCount = params.GetCount();
  if (paramCount != filter->GetParamCount()) {
    params.Fail("filter " + Quote(filter->GetName()) + " takes " +
                std::to_string(filter->GetParamCount()) + " params, got " +
                std::to_string(paramCount));
  }
  std::string_view paramNames[DataSourceFilter::MaxParams];
  for (int index = 0; index < paramCount; index++) {
    const YamlNode param = params.GetItem(index);
    paramNames[index] = param.GetScalar();
    const DataSourceTypeId paramType =
        FindSourceType(element, paramNames[index]);
    if (paramType == nullptr) {
      param.Fail("unknown data source " + Quote(paramNames[index]));
    }
    if (paramType != filter->GetParamType(index)) {
      param.Fail("filter " + Quote(filter->GetName()) +
                 " does not take the value type of " +
                 Quote(paramNames[index]));
    }
  }
  element.GetLocalSources().AddFiltered(name.GetScalar(), *filter, paramNames,
                                        paramCount);
}

void zorynth::UIAsset::ApplyFields(UIElement &element, YamlNode description,
                                   AssetManager &assets) const {
  const YamlNode sources = description.Find(SourcesKey);
  if (sources.IsValid()) {
    AddSources(element, sources, assets);
  }
  YamlFieldReader reader(description, assets);
  reader.SetDataSourceScope(&element);
  reader.SetUIAsset(this);
  reader.Skip(TypeKey);
  reader.Skip(ChildrenKey);
  reader.Skip(SourcesKey);
  reader.Skip(YamlHierarchy::ParentKey);
  element.Describe(reader);
  reader.CheckAllFieldsRead();
}

void zorynth::UIAsset::AddChildren(UIElement &parent, YamlNode children,
                                   AssetManager &assets) const {
  const int count = children.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode description = children.GetValue(index);
    const UIElementType &type =
        *UIElementRegistry::Find(description.Find(TypeKey).GetScalar());
    const Handle<UIElement> child = type.AddTo(parent);
    child.Get().SetName(children.GetKey(index).GetScalar());
    ApplyFields(child.Get(), description, assets);
    const YamlNode grandChildren = description.Find(ChildrenKey);
    if (grandChildren.IsValid()) {
      AddChildren(child.Get(), grandChildren, assets);
    }
  }
}
