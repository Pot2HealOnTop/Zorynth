#ifndef __POLYMORPHIC_TYPE
#define __POLYMORPHIC_TYPE

#include "core/Fatal.h"
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>

namespace zorynth {
template <typename Base> struct PolymorphicType {
  std::string_view Name;
  std::unique_ptr<Base> (*Create)() = nullptr;
  bool (*IsInstance)(const Base &object) = nullptr;
};

template <typename Base> class PolymorphicRegistry {
public:
  static constexpr int MaxTypes = 32;

  static void Register(const PolymorphicType<Base> &type) {
    PolymorphicRegistry &registry = Instance();
    for (int index = 0; index < registry.m_count; index++) {
      if (registry.m_types[index].Name == type.Name) {
        Fatal("PolymorphicRegistry::Register: type '" + std::string(type.Name) +
              "' is registered twice");
      }
    }
    if (registry.m_count >= MaxTypes) {
      Fatal("PolymorphicRegistry::Register: too many types");
    }
    registry.m_types[registry.m_count] = type;
    registry.m_count++;
  }

  static int GetCount() { return Instance().m_count; }
  static const PolymorphicType<Base> &Get(int index) {
    if (index < 0 || index >= GetCount()) {
      Fatal("PolymorphicRegistry::Get: index out of range");
    }
    return Instance().m_types[index];
  }

private:
  static PolymorphicRegistry &Instance() {
    static PolymorphicRegistry registry;
    return registry;
  }

  PolymorphicType<Base> m_types[MaxTypes]{};
  int m_count = 0;
};

template <typename Base, typename Derived> class PolymorphicRegistration {
  static_assert(std::is_base_of_v<Base, Derived>,
                "Derived must derive from Base");
  static_assert(std::is_default_constructible_v<Derived>,
                "Derived must be default constructible");

public:
  explicit PolymorphicRegistration(std::string_view name) {
    PolymorphicRegistry<Base>::Register({name, Create, IsInstance});
  }

private:
  static std::unique_ptr<Base> Create() { return std::make_unique<Derived>(); }
  static bool IsInstance(const Base &object) {
    return typeid(object) == typeid(Derived);
  }
};
} // namespace zorynth

#define REGISTER_POLYMORPHIC(base, type)                                       \
  const zorynth::PolymorphicRegistration<zorynth::base, zorynth::type>         \
      type##Registration(#type)

#endif // __POLYMORPHIC_TYPE
