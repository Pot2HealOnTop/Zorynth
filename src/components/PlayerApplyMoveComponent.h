#ifndef __PLAYER_APPLY_MOVE_COMPONENT
#define __PLAYER_APPLY_MOVE_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class MovementComponent;

class PlayerApplyMoveComponent : public Component {
public:
  explicit PlayerApplyMoveComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

private:
  Handle<MovementComponent> m_movement;
};
} // namespace zorynth

#endif // __PLAYER_APPLY_MOVE_COMPONENT
