#include "assets/UILayout.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetManager.h"
#include "assets/UIAsset.h"
#include "core/Handle.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"
#include "data/DataSourceValueType.h"
#include "data/LocalDataSources.h"
#include "ui/UIElement.h"
#include "ui/UIElementType.h"
#include "yaml/YamlFieldReader.h"
#include <memory>
#include <string>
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

int FindSourceName(const zorynth::YamlNode *names, int count,
                   std::string_view name) {
  for (int index = 0; index < count; index++) {
    if (names[index].GetScalar() == name) {
      return index;
    }
  }
  return count;
}
} // namespace

zorynth::UILayout::~UILayout() = default;

void zorynth::UILayout::AddRoot(YamlNode root, int level,
                                AssetManager &assets) {
  CheckElement(root, ElementLayerKind::Root);
  ReadRootType(root, level);
  AddRootLayer(root, level, assets);
}

void zorynth::UILayout::AddInstanceRoot(YamlNode description, int level,
                                        AssetManager &assets) {
  CheckElement(description, ElementLayerKind::Instance);
  AddRootLayer(description, level, assets);
}

void zorynth::UILayout::BuildInstances(AssetManager &assets) {
  for (int index = 0; index < m_elementCount; index++) {
    ElementLayers &element = m_elements[index];
    if (!element.Reference.IsValid()) {
      continue;
    }
    element.Instance = std::make_unique<UILayout>();
    element.Reference->AddLevelsTo(*element.Instance, assets);
    const int firstLevel = element.Reference->GetLevelCount();
    for (int layer = 0; layer < element.LayerCount; layer++) {
      element.Instance->AddInstanceRoot(element.Layers[layer],
                                        firstLevel + layer, assets);
    }
    element.Instance->BuildInstances(assets);
  }
}

void zorynth::UILayout::AddRootLayer(YamlNode root, int level,
                                     AssetManager &assets) {
  if (m_rootLayerCount >= MaxLayers) {
    root.Fail("too many layers on the root of this element (max " +
              std::to_string(MaxLayers) + ")");
  }
  m_rootLayers[m_rootLayerCount] = root;
  m_rootLayerCount++;
  const YamlNode children = root.Find(ChildrenKey);
  if (children.IsValid()) {
    CollectChildren(children, RootIndex, level, assets);
  }
}

zorynth::Handle<zorynth::UIElement>
zorynth::UILayout::Instantiate(UIElement &parent, AssetManager &assets) const {
  const Handle<UIElement> element = m_rootType != nullptr
                                        ? m_rootType->AddTo(parent)
                                        : parent.AddChild<UIElement>();
  ApplyTo(element.Get(), assets);
  return element;
}

void zorynth::UILayout::ApplyTo(UIElement &element,
                                AssetManager &assets) const {
  if (m_rootType != nullptr && !m_rootType->IsInstance(element)) {
    Fatal("UILayout::ApplyTo: this ui asset applies to a '" +
          std::string(m_rootType->Name) + "' element");
  }
  element.MarkAsAssetRoot();
  ApplyLayers(element, m_rootLayers, m_rootLayerCount, assets);
  AddChildren(element, RootIndex, assets);
}

void zorynth::UILayout::CheckElement(YamlNode description,
                                     ElementLayerKind kind) {
  if (!description.IsMapping()) {
    description.Fail("expected a mapping describing the element");
  }
  const YamlNode type = description.Find(TypeKey);
  if (kind == ElementLayerKind::Override && type.IsValid()) {
    type.Fail("this element is already declared, its " + Quote(TypeKey) +
              " cannot change");
  }
  if (kind == ElementLayerKind::Declaration && !type.IsValid()) {
    description.Fail("missing " + Quote(TypeKey) + " key");
  }
  const YamlNode pass = description.Find(PassKey);
  if (kind == ElementLayerKind::Root && pass.IsValid()) {
    pass.Fail("the root of a ui asset has no " + Quote(PassKey) +
              ", it is given where the asset is used");
  }
  const YamlNode parent = description.Find(YamlHierarchy::ParentKey);
  if (kind != ElementLayerKind::Root && parent.IsValid()) {
    parent.Fail("only the root of a ui asset has a " +
                Quote(YamlHierarchy::ParentKey));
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

void zorynth::UILayout::ReadRootType(YamlNode root, int level) {
  const YamlNode type = root.Find(TypeKey);
  if (!type.IsValid()) {
    return;
  }
  if (level > 0) {
    type.Fail("only the first ancestor of a ui asset declares the " +
              Quote(TypeKey) + " of its root");
  }
  m_rootType = UIElementRegistry::Find(type.GetScalar());
  if (m_rootType == nullptr) {
    type.Fail("the root " + Quote(TypeKey) +
              " must be a ui element type registered in C++, unknown " +
              Quote(type.GetScalar()));
  }
}

zorynth::AssetHandle<zorynth::UIAsset>
zorynth::UILayout::FindReference(YamlNode type, AssetManager &assets) {
  if (UIElementRegistry::Find(type.GetScalar()) != nullptr) {
    return {};
  }
  const SoftAsset<UIAsset> reference =
      assets.FindByPath<UIAsset>(type.GetScalar());
  if (reference.IsNull()) {
    type.Fail("unknown ui element type or ui asset " + Quote(type.GetScalar()));
  }
  if (UIAsset::IsLoading(assets.GetPath(reference.GetKey()))) {
    type.Fail("ui asset " + Quote(type.GetScalar()) + " contains itself");
  }
  return assets.Load(reference.GetKey());
}

void zorynth::UILayout::CollectChildren(YamlNode children, int parentIndex,
                                        int level, AssetManager &assets) {
  const int count = children.GetCount();
  for (int index = 0; index < count; index++) {
    const YamlNode description = children.GetValue(index);
    const int elementIndex = AddLayer(children.GetKey(index), description,
                                      parentIndex, level, assets);
    const YamlNode grandChildren = description.Find(ChildrenKey);
    if (grandChildren.IsValid() &&
        !m_elements[elementIndex].Reference.IsValid()) {
      CollectChildren(grandChildren, elementIndex, level, assets);
    }
  }
}

int zorynth::UILayout::AddLayer(YamlNode id, YamlNode description,
                                int parentIndex, int level,
                                AssetManager &assets) {
  if (!IsValidAssetName(id.GetScalar())) {
    id.Fail("element id must be lowercase letters, digits or '_'");
  }
  const int existingIndex = FindElement(id.GetScalar());
  if (existingIndex == NotFound) {
    if (m_elementCount >= MaxElements) {
      id.Fail("too many elements (max " + std::to_string(MaxElements) + ")");
    }
    CheckElement(description, ElementLayerKind::Declaration);
    ElementLayers &element = m_elements[m_elementCount];
    element.Reference = FindReference(description.Find(TypeKey), assets);
    CheckPassAllowed(description, element);
    element.Id = id;
    element.ParentIndex = parentIndex;
    element.LastLevel = level;
    element.Layers[0] = description;
    element.LayerCount = 1;
    m_elementCount++;
    return m_elementCount - 1;
  }
  ElementLayers &element = m_elements[existingIndex];
  if (element.LastLevel == level) {
    id.Fail("element id " + Quote(id.GetScalar()) +
            " is already used in this ui asset");
  }
  if (element.ParentIndex != parentIndex) {
    id.Fail("element id " + Quote(id.GetScalar()) +
            " is declared under another parent by a parent asset");
  }
  CheckElement(description, ElementLayerKind::Override);
  CheckPassAllowed(description, element);
  if (element.LayerCount >= MaxLayers) {
    id.Fail("too many layers on element " + Quote(id.GetScalar()) + " (max " +
            std::to_string(MaxLayers) + ")");
  }
  element.LastLevel = level;
  element.Layers[element.LayerCount] = description;
  element.LayerCount++;
  return existingIndex;
}

int zorynth::UILayout::FindElement(std::string_view id) const {
  for (int index = 0; index < m_elementCount; index++) {
    if (m_elements[index].Id.GetScalar() == id) {
      return index;
    }
  }
  return NotFound;
}

bool zorynth::UILayout::HasId(std::string_view id) const {
  return FindElement(id) != NotFound;
}

void zorynth::UILayout::AddSources(UIElement &element, const YamlNode *layers,
                                   int layerCount, AssetManager &assets) {
  YamlNode names[LocalDataSources::MaxSources]{};
  YamlNode descriptions[LocalDataSources::MaxSources]{};
  int count = 0;
  for (int layer = 0; layer < layerCount; layer++) {
    const YamlNode sources = layers[layer].Find(SourcesKey);
    if (!sources.IsValid()) {
      continue;
    }
    if (!sources.IsMapping()) {
      sources.Fail("expected a mapping of data source names");
    }
    for (int index = 0; index < sources.GetCount(); index++) {
      const YamlNode name = sources.GetKey(index);
      const int found = FindSourceName(names, count, name.GetScalar());
      if (found == count) {
        if (count >= LocalDataSources::MaxSources) {
          name.Fail("too many data sources on this element (max " +
                    std::to_string(LocalDataSources::MaxSources) + ")");
        }
        names[count] = name;
        count++;
      }
      descriptions[found] = sources.GetValue(index);
    }
  }
  for (int index = 0; index < count; index++) {
    AddSource(element, names[index], descriptions[index], assets);
  }
}

void zorynth::UILayout::AddSource(UIElement &element, YamlNode name,
                                  YamlNode description, AssetManager &assets) {
  if (!DataSourceDeclaration::IsValidName(name.GetScalar())) {
    name.Fail("data source name must be lowercase letters, digits, '_' "
              "or '.'");
  }
  if (description.IsScalar()) {
    AddDefaultValueSource(element, name, description, assets);
  } else if (!description.IsMapping()) {
    description.Fail("expected a value type or a mapping describing the data "
                     "source");
  } else if (description.Find(SourceFilterKey).IsValid()) {
    AddFilteredSource(element, name, description);
  } else if (description.Find(TypeKey).IsValid()) {
    AddValueSource(element, name, description, assets);
  } else {
    description.Fail("expected a " + Quote(TypeKey) + " or a " +
                     Quote(SourceFilterKey) + " key");
  }
}

void zorynth::UILayout::AddDefaultValueSource(UIElement &element, YamlNode name,
                                              YamlNode typeName,
                                              AssetManager &assets) {
  const DataSourceValueType *type =
      DataSourceValueType::Find(typeName.GetScalar());
  if (type == nullptr) {
    typeName.Fail("unknown data source value type " +
                  Quote(typeName.GetScalar()));
  }
  YamlFieldReader reader(YamlNode{}, assets);
  element.GetLocalSources().AddValue(name.GetScalar(),
                                     type->CreateValue(reader, SourceValueKey));
}

void zorynth::UILayout::AddValueSource(UIElement &element, YamlNode name,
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
  std::unique_ptr<DataSourceBase> editorSource =
      type->CreateValue(reader, EditorValueKey);
  reader.CheckAllFieldsRead();
  const bool usesEditorValue =
      element.IsEditTime() && description.Find(EditorValueKey).IsValid();
  element.GetLocalSources().AddValue(
      name.GetScalar(), std::move(usesEditorValue ? editorSource : source));
}

void zorynth::UILayout::AddFilteredSource(UIElement &element, YamlNode name,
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

void zorynth::UILayout::ApplyLayers(UIElement &element, const YamlNode *layers,
                                    int layerCount,
                                    AssetManager &assets) const {
  AddSources(element, layers, layerCount, assets);
  for (int layer = 0; layer < layerCount; layer++) {
    ApplyFields(element, layers[layer], assets);
  }
}

void zorynth::UILayout::ApplyFields(UIElement &element, YamlNode description,
                                    AssetManager &assets) const {
  YamlFieldReader reader(description, assets);
  reader.SetDataSourceScope(&element);
  reader.SetUILayout(this);
  reader.Skip(TypeKey);
  reader.Skip(ChildrenKey);
  reader.Skip(SourcesKey);
  reader.Skip(YamlHierarchy::ParentKey);
  reader.Skip(PassKey);
  element.Describe(reader);
  reader.CheckAllFieldsRead();
}

void zorynth::UILayout::AddChildren(UIElement &parent, int parentIndex,
                                    AssetManager &assets) const {
  for (int index = 0; index < m_elementCount; index++) {
    const ElementLayers &element = m_elements[index];
    if (element.ParentIndex != parentIndex) {
      continue;
    }
    if (element.Instance != nullptr) {
      const Handle<UIElement> instance =
          element.Instance->Instantiate(parent, assets);
      instance.Get().SetName(element.Id.GetScalar());
      PassSources(instance.Get(), parent, element);
      continue;
    }
    const UIElementType &type =
        *UIElementRegistry::Find(element.Layers[0].Find(TypeKey).GetScalar());
    const Handle<UIElement> child = type.AddTo(parent);
    child.Get().SetName(element.Id.GetScalar());
    ApplyLayers(child.Get(), element.Layers, element.LayerCount, assets);
    AddChildren(child.Get(), index, assets);
  }
}

void zorynth::UILayout::CheckPassAllowed(YamlNode description,
                                         const ElementLayers &element) {
  const YamlNode pass = description.Find(PassKey);
  if (pass.IsValid() && !element.Reference.IsValid()) {
    pass.Fail("only an element made from a ui asset takes " + Quote(PassKey));
  }
}

void zorynth::UILayout::PassSources(UIElement &instance,
                                    const UIElement &parent,
                                    const ElementLayers &element) {
  YamlNode names[LocalDataSources::MaxSources]{};
  YamlNode sourceNames[LocalDataSources::MaxSources]{};
  int count = 0;
  for (int layer = 0; layer < element.LayerCount; layer++) {
    const YamlNode pass = element.Layers[layer].Find(PassKey);
    if (!pass.IsValid()) {
      continue;
    }
    if (!pass.IsMapping()) {
      pass.Fail("expected a mapping {passed name: data source name}");
    }
    for (int index = 0; index < pass.GetCount(); index++) {
      const YamlNode name = pass.GetKey(index);
      const int found = FindSourceName(names, count, name.GetScalar());
      if (found == count) {
        if (count >= LocalDataSources::MaxSources) {
          name.Fail("too many passed sources (max " +
                    std::to_string(LocalDataSources::MaxSources) + ")");
        }
        names[count] = name;
        count++;
      }
      sourceNames[found] = pass.GetValue(index);
    }
  }
  for (int index = 0; index < count; index++) {
    PassSource(instance, parent, names[index], sourceNames[index]);
  }
}

void zorynth::UILayout::PassSource(UIElement &instance, const UIElement &parent,
                                   YamlNode name, YamlNode sourceName) {
  const DataSourceTypeId passedType =
      instance.GetLocalSources().FindType(name.GetScalar());
  if (passedType == nullptr) {
    name.Fail("the ui asset declares no source " + Quote(name.GetScalar()) +
              " on its root");
  }
  if (!sourceName.IsScalar()) {
    sourceName.Fail("expected a data source name");
  }
  const DataSourceTypeId sourceType =
      FindSourceType(parent, sourceName.GetScalar());
  if (sourceType == nullptr) {
    sourceName.Fail("unknown data source " + Quote(sourceName.GetScalar()));
  }
  if (sourceType != passedType) {
    sourceName.Fail("data source " + Quote(sourceName.GetScalar()) +
                    " does not hold the value type of " +
                    Quote(name.GetScalar()));
  }
  instance.PassSourceByName(name.GetScalar(), sourceName.GetScalar());
}
