#include "assets/UIAsset.h"
#include "assets/AssetDeclaration.h"
#include "core/Handle.h"
#include "ui/UIElementType.h"
#include "yaml/YamlFieldReader.h"
#include <filesystem>
#include <string>
#include <system_error>

namespace {
std::string Quote(std::string_view text) {
  return "'" + std::string(text) + "'";
}
} // namespace

bool zorynth::UIAsset::Load(std::string_view path, AssetManager &) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_document.Load(path);
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid()) {
    return true;
  }
  CheckElement(root, true);
  const YamlNode children = root.Find(ChildrenKey);
  if (children.IsValid()) {
    CollectChildren(children);
  }
  return true;
}

void zorynth::UIAsset::ApplyTo(UIElement &element, AssetManager &assets) const {
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid()) {
    return;
  }
  ApplyFields(element, root, assets);
  const YamlNode children = root.Find(ChildrenKey);
  if (children.IsValid()) {
    AddChildren(element, children, assets);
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

void zorynth::UIAsset::ApplyFields(UIElement &element, YamlNode description,
                                   AssetManager &assets) {
  YamlFieldReader reader(description, assets);
  reader.Skip(TypeKey);
  reader.Skip(ChildrenKey);
  element.Describe(reader);
  reader.CheckAllFieldsRead();
}

void zorynth::UIAsset::AddChildren(UIElement &parent, YamlNode children,
                                   AssetManager &assets) {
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
