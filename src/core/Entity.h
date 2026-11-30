#ifndef __ENTITY
#define __ENTITY

#include "components/Component.h"
#include <cassert>
#include <cstddef>
#include <type_traits>

namespace zorynth {
class World;
struct GameContext;
class Entity {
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
    return TryGetComponent<T>() != nullptr;
  }

  template <typename T> const T &GetComponent() const {
    const T *component = TryGetComponent<T>();
    assert(component != nullptr && "Entity::GetComponent: component missing");
    return *component;
  }

  template <typename T> T &GetComponent() {
    T *component = TryGetComponent<T>();
    assert(component != nullptr && "Entity::GetComponent: component missing");
    return *component;
  }

  template <typename T> const T *TryGetComponent() const {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    for (std::size_t index = 0; index < m_componentCount; index++) {
      if (const T *casted = dynamic_cast<const T *>(m_components[index])) {
        return casted;
      }
    }
    return nullptr;
  }

  template <typename T> T *TryGetComponent() {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    for (std::size_t index = 0; index < m_componentCount; index++) {
      if (T *casted = dynamic_cast<T *>(m_components[index])) {
        return casted;
      }
    }
    return nullptr;
  }

  World &GetWorld() { return m_world; }
  const World &GetWorld() const { return m_world; }

  bool IsValid() const;
  void Destroy();

protected:
  virtual void Initialize_impl(const GameContext &context) = 0;
  virtual void Update_impl(const GameContext &context) = 0;
  virtual void CleanUp_impl(const GameContext &context) = 0;

  virtual void RegisterComponents();

  void Register(Component &component);

private:
  friend class World;

  World &m_world;
  Component *m_components[MaxComponents]{};
  std::size_t m_componentCount = 0;
  bool m_isPendingDestroy = false;
};
} // namespace zorynth

#endif // __ENTITY
