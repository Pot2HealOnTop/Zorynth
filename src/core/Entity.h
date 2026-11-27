#ifndef __ENTITY
#define __ENTITY

#include <cassert>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace zorynth {
class Component;
class World;
struct GameContext;
class Entity {
public:
  Entity() = default;
  Entity(const Entity &) = delete;
  Entity(Entity &&) = delete;
  Entity &operator=(const Entity &) = delete;
  Entity &operator=(Entity &&) = delete;
  virtual ~Entity() = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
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
    return TryGetComponent<T>();
  }

  template <typename T> T *TryGetComponent() {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from zorynth::Component");
    for (const Component *component : m_components) {
      if (const T *casted = dynamic_cast<const T *>(component)) {
        return casted;
      }
    }
    return nullptr;
  }

  bool IsValid() const;
  void Destroy();

protected:
  virtual void Initialize_impl(const GameContext &context) = 0;
  virtual void Update_impl(const GameContext &context) = 0;
  virtual void CleanUp_impl(const GameContext &context) = 0;

  // Concrete entities register their components here.
  virtual void RegisterComponents();

  void Register(Component &component);

private:
  friend class World;

  std::vector<Component *> m_components{};
  std::weak_ptr<World> m_world{};
  bool m_isPendingDestroy = false;
};
} // namespace zorynth

#endif // __ENTITY
