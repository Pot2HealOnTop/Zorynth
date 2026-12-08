#ifndef __SPEED_STAT_COMPONENT
#define __SPEED_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class MovementComponent;

class SpeedStatComponent : public Component {
public:
  explicit SpeedStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

private:
  Handle<MovementComponent> m_movement;
  float m_base = 0.f;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __SPEED_STAT_COMPONENT
