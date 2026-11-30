#ifndef __ENTITY
#define __ENTITY

#include "core/Component.h"
#include "core/Handle.h"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace zorynth {
class World;
class ZObjectRegistry;
struct GameContext;
class Entity : public ZObject {
public:
  static constexpr std::size_t MaxComponents = 8;

  explicit Entity(World &world) : m_world(world) {}
  Entity(const Entity &) = delete;
  Entity(Entity &&) = delete;
  Entity &operator=(const Entity &) = delete;
  Entity &operator=(Entity &&) = delete;
  virtual ~Entity() = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void Render(sf::RenderTarget &target) const;
  void CleanUp(const GameContext &context);

  template <typename T> bool HasComponent() const {
    return GetComponent<T>().IsValid();
  }

  template <typename T> Handle<T> GetComponent() {
    return FindComponent<T>();
  }

  template <typename T> Handle<const T> GetComponent() const {
    return FindComponent<T>();
  }

  World &GetWorld() { return m_world; }
  const World &GetWorld() const { return m_world; }

  bool IsValid() const;
  void Destroy();

protected:
  virtual void Initialize_impl(const GameContext &context) = 0;
  virtual void Update_impl(const GameContext &context) = 0;
  virtual void CleanUp_impl(const GameContext &context) = 0;

  template <typename T, typename... Args>
  OwningHandle<T> CreateComponent(Args &&...args) {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    OwningHandle<T> component = OwningHandle<T>::Create(
        GetObjectRegistry(), HandleOf(*this), std::forward<Args>(args)...);
    Register(component.GetHandle());
    return component;
  }

private:
  friend class World;

  template <typename T> Handle<T> FindComponent() const {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    for (std::size_t index = 0; index < m_componentCount; index++) {
      const Handle<T> component = m_components[index].Cast<T>();
      if (component.IsValid()) {
        return component;
      }
    }
    return {};
  }

  ZObjectRegistry &GetObjectRegistry();
  void Register(Handle<Component> component);

  World &m_world;
  Handle<Component> m_components[MaxComponents]{};
  std::size_t m_componentCount = 0;
  bool m_isPendingDestroy = false;
};
} // namespace zorynth

#endif // __ENTITY
