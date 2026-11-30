#ifndef __COMPONENT
#define __COMPONENT

namespace sf {
class RenderTarget;
}

namespace zorynth {
struct GameContext;
class Entity;
class Component {
public:
  explicit Component(Entity &owner) : m_owner(owner) {}
  Component(const Component &) = delete;
  Component(Component &&) = delete;
  Component &operator=(const Component &) = delete;
  Component &operator=(Component &&) = delete;
  virtual ~Component() = default;

  virtual void Initialize(const GameContext &context) = 0;
  virtual void Update(const GameContext &context) = 0;
  virtual void Render(sf::RenderTarget &target) const;
  virtual void CleanUp(const GameContext &context) = 0;

  Entity &GetOwner() { return m_owner; }
  const Entity &GetOwner() const { return m_owner; }

private:
  Entity &m_owner;
};
} // namespace zorynth

#endif // __COMPONENT
