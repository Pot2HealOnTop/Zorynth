#ifndef __FIELD_VISITOR
#define __FIELD_VISITOR

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "assets/SoftAsset.h"
#include "core/Component.h"
#include "core/EnumName.h"
#include "core/Handle.h"
#include "core/PolymorphicType.h"
#include "data/DataSourceBase.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>

namespace zorynth {
template <typename T> class BindableValue;
class GlobalCommandList;
class UICommandList;

class FieldVisitor {
public:
  virtual ~FieldVisitor() = default;

  virtual void Field(std::string_view name, bool &value) = 0;
  virtual void Field(std::string_view name, int &value) = 0;
  virtual void Field(std::string_view name, float &value) = 0;
  virtual void Field(std::string_view name, sf::Vector2f &value) = 0;
  virtual void Field(std::string_view name, sf::Vector2i &value) = 0;
  virtual void Field(std::string_view name, sf::Angle &value) = 0;
  virtual void Field(std::string_view name, sf::Time &value) = 0;
  virtual void Field(std::string_view name, sf::Color &value) = 0;
  virtual void Field(std::string_view name, sf::IntRect &value) = 0;
  virtual void Field(std::string_view name, std::string &value) = 0;
  virtual void Field(std::string_view name, UICommandList &value) = 0;
  virtual void Field(std::string_view name,
                     std::unique_ptr<UICommandList> &value) = 0;
  virtual void Field(std::string_view name, GlobalCommandList &value) = 0;

  template <std::size_t Count>
  void Field(std::string_view name, sf::Time (&values)[Count]) {
    TimeListField(name, values, static_cast<int>(Count));
  }

  template <typename T, std::size_t Capacity>
  void Field(std::string_view name, T (&items)[Capacity], int &count) {
    FieldVisitor *itemFields =
        BeginItemFields(name, static_cast<int>(Capacity));
    if (itemFields != nullptr) {
      T item{};
      item.Describe(*itemFields);
      EndObject();
      return;
    }
    if (!BeginObjectList(name, count, static_cast<int>(Capacity))) {
      return;
    }
    for (int index = 0; index < static_cast<int>(Capacity); index++) {
      if (index >= count) {
        items[index] = T{};
        continue;
      }
      items[index].Describe(BeginListItem(index));
      EndObject();
    }
  }

  template <typename E, std::size_t Count>
    requires std::is_enum_v<E>
  void Field(std::string_view name, E &value,
             const EnumName<E> (&enumNames)[Count]) {
    std::string_view names[Count];
    int index = -1;
    for (std::size_t entry = 0; entry < Count; entry++) {
      names[entry] = enumNames[entry].Name;
      if (enumNames[entry].Value == value) {
        index = static_cast<int>(entry);
      }
    }
    EnumField(name, index, names, static_cast<int>(Count));
    if (index >= 0) {
      value = enumNames[index].Value;
    }
  }

  template <typename E, std::size_t Count>
    requires std::is_enum_v<E>
  void Field(std::string_view name, std::uint32_t &mask,
             const EnumName<E> (&enumNames)[Count]) {
    std::string_view names[Count];
    bool isSet[Count];
    std::uint32_t namedBits = 0;
    for (std::size_t entry = 0; entry < Count; entry++) {
      const std::uint32_t bit =
          1u << static_cast<unsigned>(enumNames[entry].Value);
      names[entry] = enumNames[entry].Name;
      isSet[entry] = (mask & bit) != 0;
      namedBits |= bit;
    }
    EnumListField(name, isSet, names, static_cast<int>(Count));
    mask &= ~namedBits;
    for (std::size_t entry = 0; entry < Count; entry++) {
      if (isSet[entry]) {
        mask |= 1u << static_cast<unsigned>(enumNames[entry].Value);
      }
    }
  }

  template <typename T> void Field(std::string_view name, Handle<T> &value) {
    using Type = std::remove_const_t<T>;
    static_assert(std::is_base_of_v<Component, Type>,
                  "only component handles can be described");
    Handle<Component> component;
    if (ComponentField(name, IsComponentOf<Type>, component)) {
      value = component.template Cast<Type>();
    }
  }

  template <typename T> void Field(std::string_view name, SoftAsset<T> &value) {
    std::uint64_t key = value.GetKey().GetValue();
    AssetField(name, key, GetAssetTypeId<T>());
    value = SoftAsset<T>::FromKeyValue(key);
  }

  template <typename T>
  void Field(std::string_view name, AssetHandle<T> &value) {
    SoftAsset<T> asset = value;
    const SoftAsset<T> previous = asset;
    Field(name, asset);
    if (!(asset == previous)) {
      value = asset.Load(GetAssets());
    }
  }

  template <typename T>
  void Field(std::string_view name, std::unique_ptr<T> &value) {
    using Registry = PolymorphicRegistry<T>;
    const int count = Registry::GetCount();
    std::string_view names[Registry::MaxTypes];
    int index = -1;
    for (int entry = 0; entry < count; entry++) {
      names[entry] = Registry::Get(entry).Name;
      if (value && Registry::Get(entry).IsInstance(*value)) {
        index = entry;
      }
    }
    FieldVisitor *typeFields = BeginObjectFields(name, names, count);
    if (typeFields != nullptr) {
      for (int entry = 0; entry < count; entry++) {
        BeginObjectType(names[entry]);
        Registry::Get(entry).Create()->Describe(*typeFields);
      }
      EndObject();
      return;
    }
    FieldVisitor *object = BeginObject(name, index, names, count);
    if (object == nullptr) {
      return;
    }
    const PolymorphicType<T> &type = Registry::Get(index);
    if (!value || !type.IsInstance(*value)) {
      value = type.Create();
    }
    value->Describe(*object);
    EndObject();
  }

  template <typename T>
  void Field(std::string_view name, BindableValue<T> &value) {
    std::string sourceName;
    std::string fieldName;
    std::string filterName;
    const BindingFieldKind kind = BindingField(
        name, sourceName, fieldName, filterName, GetDataSourceTypeId<T>());
    if (kind == BindingFieldKind::Source) {
      value.SetSource(sourceName, fieldName, filterName);
      FieldVisitor *editorValue = BeginBindingEditorValue();
      if (editorValue != nullptr) {
        T rawEditorValue{};
        editorValue->Field(name, rawEditorValue);
        value.SetEditorValue(rawEditorValue);
      }
    } else if (kind == BindingFieldKind::Value) {
      T rawValue = value.GetValue();
      Field(name, rawValue);
      value.SetValue(rawValue);
    }
  }

protected:
  enum class BindingFieldKind { Absent, Value, Source };

  virtual BindingFieldKind BindingField(std::string_view name,
                                        std::string &sourceName,
                                        std::string &fieldName,
                                        std::string &filterName,
                                        DataSourceTypeId valueType) = 0;
  virtual FieldVisitor *BeginObject(std::string_view name, int &typeIndex,
                                    const std::string_view *typeNames,
                                    int typeCount) = 0;
  virtual void EndObject() = 0;
  virtual bool BeginObjectList(std::string_view name, int &count,
                               int capacity) = 0;
  virtual FieldVisitor &BeginListItem(int index) = 0;
  virtual FieldVisitor *BeginItemFields(std::string_view, int) {
    return nullptr;
  }
  virtual FieldVisitor *BeginObjectFields(std::string_view,
                                          const std::string_view *, int) {
    return nullptr;
  }
  virtual void BeginObjectType(std::string_view) {}
  virtual FieldVisitor *BeginBindingEditorValue() { return nullptr; }
  virtual void EnumListField(std::string_view name, bool *isSet,
                             const std::string_view *names, int count) = 0;
  virtual void TimeListField(std::string_view name, sf::Time *values,
                             int capacity) = 0;
  virtual bool ComponentField(std::string_view name,
                              bool (*isInstance)(const Component &component),
                              Handle<Component> &component) = 0;
  virtual void AssetField(std::string_view name, std::uint64_t &key,
                          AssetTypeId type) = 0;
  virtual AssetManager &GetAssets() = 0;
  virtual void EnumField(std::string_view name, int &index,
                         const std::string_view *names, int count) = 0;

  template <typename T> static SoftAsset<T> MakeSoftAsset(std::uint64_t key) {
    return SoftAsset<T>::FromKeyValue(key);
  }

private:
  template <typename T> static bool IsComponentOf(const Component &component) {
    return dynamic_cast<const T *>(&component) != nullptr;
  }
};
} // namespace zorynth

#endif // __FIELD_VISITOR
