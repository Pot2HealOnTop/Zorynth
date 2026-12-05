#ifndef __POLYMORPHIC_TYPE
#define __POLYMORPHIC_TYPE

#include <memory>
#include <string_view>
#include <typeinfo>

namespace zorynth {
template <typename Base> struct PolymorphicType {
  std::string_view Name;
  std::unique_ptr<Base> (*Create)();
  bool (*IsInstance)(const Base &object);
};

template <typename Base, typename Derived>
std::unique_ptr<Base> CreatePolymorphic() {
  return std::make_unique<Derived>();
}

template <typename Base, typename Derived>
bool IsPolymorphicInstance(const Base &object) {
  return typeid(object) == typeid(Derived);
}

template <typename Base> struct PolymorphicTypes;
} // namespace zorynth

#endif // __POLYMORPHIC_TYPE
