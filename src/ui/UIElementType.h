#ifndef __UI_ELEMENT_TYPE
#define __UI_ELEMENT_TYPE

#include "core/Fatal.h"
#include "core/Handle.h"
#include "ui/UIElement.h"
#include <string>
#include <string_view>
#include <type_traits>

namespace zorynth {
struct UIElementType {
  std::string_view Name;
  Handle<UIElement> (*AddTo)(UIElement &parent) = nullptr;
  bool (*IsInstance)(const UIElement &element) = nullptr;
};

class UIElementRegistry {
public:
  static constexpr int MaxTypes = 64;

  static void Register(const UIElementType &type) {
    UIElementRegistry &registry = Instance();
    if (registry.FindByName(type.Name) != nullptr) {
      Fatal("UIElementRegistry::Register: type '" + std::string(type.Name) +
            "' is registered twice");
    }
    if (registry.m_count >= MaxTypes) {
      Fatal("UIElementRegistry::Register: too many types");
    }
    registry.m_types[registry.m_count] = type;
    registry.m_count++;
  }

  static const UIElementType *Find(std::string_view name) {
    return Instance().FindByName(name);
  }

  static int GetCount() { return Instance().m_count; }
  static const UIElementType &Get(int index) {
    if (index < 0 || index >= GetCount()) {
      Fatal("UIElementRegistry::Get: index out of range");
    }
    return Instance().m_types[index];
  }

private:
  static UIElementRegistry &Instance() {
    static UIElementRegistry registry;
    return registry;
  }

  const UIElementType *FindByName(std::string_view name) const {
    for (int index = 0; index < m_count; index++) {
      if (m_types[index].Name == name) {
        return &m_types[index];
      }
    }
    return nullptr;
  }

  UIElementType m_types[MaxTypes]{};
  int m_count = 0;
};

template <typename T> class UIElementRegistration {
  static_assert(std::is_base_of_v<UIElement, T>,
                "T must derive from zorynth::UIElement");
  static_assert(!std::is_abstract_v<T>, "T must be a concrete UI element");

public:
  explicit UIElementRegistration(std::string_view name) {
    UIElementRegistry::Register({name, AddTo, IsInstance});
  }

private:
  static Handle<UIElement> AddTo(UIElement &parent) {
    return parent.AddChild<T>();
  }

  static bool IsInstance(const UIElement &element) {
    return dynamic_cast<const T *>(&element) != nullptr;
  }
};
} // namespace zorynth

#define REGISTER_UI_ELEMENT(type)                                              \
  const zorynth::UIElementRegistration<zorynth::type> type##Registration(#type)

#endif // __UI_ELEMENT_TYPE
