#ifndef __COMPONENT
#define __COMPONENT

#include "core/Handle.h"
#include "core/ZObject.h"

namespace zorynth {
struct GameContext;
class Entity;
class FieldVisitor;

class Component : public ZObject {
public:
  explicit Component(Handle<Entity> owner) : m_owner(owner) {}
  Component(const Component &) = delete;
  Component(Component &&) = delete;
  Component &operator=(const Component &) = delete;
  Component &operator=(Component &&) = delete;
  virtual ~Component() = default;

  virtual void Initialize(const GameContext &context) = 0;
  virtual void Update(const GameContext &context) = 0;
  virtual void CleanUp(const GameContext &context) = 0;

  virtual void Describe(FieldVisitor &) {}

  Handle<Entity> GetOwner() { return m_owner; }
  Handle<const Entity> GetOwner() const { return m_owner; }

private:
  Handle<Entity> m_owner;
};
} // namespace zorynth

#endif // __COMPONENT
