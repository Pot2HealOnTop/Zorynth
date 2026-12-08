#ifndef __ENTITY
#define __ENTITY

#include "core/Component.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace zorynth {
class World;
class ZObjectRegistry;
struct GameContext;
class Entity final : public ZObject {
public:
  static constexpr std::size_t MaxComponents = 32;

  explicit Entity(World &world) : m_world(world) {}
  Entity(const Entity &) = delete;
  Entity(Entity &&) = delete;
  Entity &operator=(const Entity &) = delete;
  Entity &operator=(Entity &&) = delete;
  ~Entity() override = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void CleanUp(const GameContext &context);
#ifdef ZORYNTH_DEBUG
  void DrawDebug(sf::RenderTarget &target) const;
#endif

  template <typename T> bool HasComponent() const {
    return GetComponent<T>().IsValid();
  }

  template <typename T> Handle<T> GetComponent() { return FindComponent<T>(); }

  template <typename T> Handle<const T> GetComponent() const {
    return FindComponent<T>();
  }

  template <typename T, typename... Args>
  Handle<T> AddComponent(Args &&...args) {
    if (HasComponent<T>()) {
      return {};
    }
    if (m_ownedCount >= MaxComponents) {
      Fatal("Entity::AddComponent: owned component capacity exceeded");
    }
    OwningHandle<T> component = CreateComponent<T>(std::forward<Args>(args)...);
    const Handle<T> handle = component.GetHandle();
    m_owned[m_ownedCount] = std::move(component);
    m_ownedCount++;
    return handle;
  }

  template <typename T> void RemoveComponent() {
    const Handle<T> component = FindComponent<T>();
    if (component.IsValid()) {
      RemoveComponent(Handle<Component>(component));
    }
  }

  void RemoveComponent(Handle<Component> component);

  std::size_t FindComponents(bool (*isInstance)(const Component &component),
                             Handle<Component> (&found)[MaxComponents]) const;

  World &GetWorld() { return m_world; }
  const World &GetWorld() const { return m_world; }

  bool IsValid() const;
  void Destroy();
  void Sleep(const GameContext &context);
  void Wake() { m_isSleeping = false; }
  bool IsSleeping() const { return m_isSleeping; }
  void SetPool(Handle<ZObject> pool) { m_pool = pool; }
  Handle<ZObject> GetPool() { return m_pool; }

private:
  friend class World;

  template <typename T, typename... Args>
  OwningHandle<T> CreateComponent(Args &&...args) {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    OwningHandle<T> component = OwningHandle<T>::Create(
        GetObjectRegistry(), HandleOf(*this), std::forward<Args>(args)...);
    Register(component.GetHandle());
    return component;
  }

  template <typename T> Handle<T> FindComponent() const {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    for (std::size_t index = 0; index < m_componentCount; index++) {
      const Handle<T> component = m_components[index].Cast<T>();
      if (component.IsValid() && !IsPendingRemove(component)) {
        return component;
      }
    }
    return {};
  }

  ZObjectRegistry &GetObjectRegistry();
  void Register(Handle<Component> component);
  void InitializePending(const GameContext &context);
  void FlushRemove(const GameContext &context);
  std::size_t FindIndex(Handle<const Component> component) const;
  std::size_t FindOwnedIndex(Handle<const Component> component) const;
  bool IsPendingRemove(Handle<const Component> component) const;

  World &m_world;
  Handle<Component> m_components[MaxComponents]{};
  std::size_t m_componentCount = 0;
  std::size_t m_initializedCount = 0;
  OwningHandle<Component> m_owned[MaxComponents]{};
  std::size_t m_ownedCount = 0;
  Handle<Component> m_pendingRemove[MaxComponents]{};
  std::size_t m_pendingRemoveCount = 0;
  bool m_isPendingDestroy = false;
  bool m_isSleeping = false;
  Handle<ZObject> m_pool;
};
} // namespace zorynth

#endif // __ENTITY
