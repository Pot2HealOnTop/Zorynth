#ifndef __FIELD_VISITOR
#define __FIELD_VISITOR

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "assets/SoftAsset.h"
#include "core/PolymorphicType.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <string_view>
#include <type_traits>

namespace zorynth {
template <typename E> struct EnumName {
  std::string_view Name;
  E Value;
};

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
    constexpr int Count =
        static_cast<int>(std::size(PolymorphicTypes<T>::List));
    const PolymorphicType<T> *types = PolymorphicTypes<T>::List;
    std::string_view names[Count];
    int index = -1;
    for (int entry = 0; entry < Count; entry++) {
      names[entry] = types[entry].Name;
      if (value && types[entry].IsInstance(*value)) {
        index = entry;
      }
    }
    FieldVisitor *object = BeginObject(name, index, names, Count);
    if (object == nullptr) {
      return;
    }
    if (!value || !types[index].IsInstance(*value)) {
      value = types[index].Create();
    }
    value->Describe(*object);
    EndObject();
  }

protected:
  virtual FieldVisitor *BeginObject(std::string_view name, int &typeIndex,
                                    const std::string_view *typeNames,
                                    int typeCount) = 0;
  virtual void EndObject() = 0;
  virtual void AssetField(std::string_view name, std::uint64_t &key,
                          AssetTypeId type) = 0;
  virtual AssetManager &GetAssets() = 0;
  virtual void EnumField(std::string_view name, int &index,
                         const std::string_view *names, int count) = 0;
};
} // namespace zorynth

#endif // __FIELD_VISITOR
