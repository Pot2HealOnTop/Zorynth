#ifndef __COMPONENT_TYPE
#define __COMPONENT_TYPE

#include "core/Component.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include <string>
#include <string_view>
#include <type_traits>

namespace zorynth {
struct ComponentType {
  std::string_view Name;
  Handle<Component> (*Add)(Entity &entity) = nullptr;
  Handle<Component> (*Find)(Entity &entity) = nullptr;
};

class ComponentRegistry {
public:
  static constexpr int MaxTypes = 128;

  static void Register(const ComponentType &type) {
    ComponentRegistry &registry = Instance();
    if (registry.FindByName(type.Name) != nullptr) {
      Fatal("ComponentRegistry::Register: type '" + std::string(type.Name) +
            "' is registered twice");
    }
    if (registry.m_count >= MaxTypes) {
      Fatal("ComponentRegistry::Register: too many types");
    }
    registry.m_types[registry.m_count] = type;
    registry.m_count++;
  }

  static const ComponentType *Find(std::string_view name) {
    return Instance().FindByName(name);
  }

  static int GetCount() { return Instance().m_count; }
  static const ComponentType &Get(int index) {
    if (index < 0 || index >= GetCount()) {
      Fatal("ComponentRegistry::Get: index out of range");
    }
    return Instance().m_types[index];
  }

private:
  static ComponentRegistry &Instance() {
    static ComponentRegistry registry;
    return registry;
  }

  const ComponentType *FindByName(std::string_view name) const {
    for (int index = 0; index < m_count; index++) {
      if (m_types[index].Name == name) {
        return &m_types[index];
      }
    }
    return nullptr;
  }

  ComponentType m_types[MaxTypes]{};
  int m_count = 0;
};

template <typename T> class ComponentRegistration {
  static_assert(std::is_base_of_v<Component, T>,
                "T must derive from zorynth::Component");
  static_assert(!std::is_abstract_v<T>, "T must be a concrete component");

public:
  explicit ComponentRegistration(std::string_view name) {
    ComponentRegistry::Register({name, Add, Find});
  }

private:
  static Handle<Component> Add(Entity &entity) {
    return entity.AddComponent<T>();
  }
  static Handle<Component> Find(Entity &entity) {
    return entity.GetComponent<T>();
  }
};
} // namespace zorynth

#define REGISTER_COMPONENT(type)                                               \
  const zorynth::ComponentRegistration<zorynth::type> type##Registration(#type)

#endif // __COMPONENT_TYPE
