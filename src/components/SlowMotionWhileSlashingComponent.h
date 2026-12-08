#ifndef __SLOW_MOTION_WHILE_SLASHING_COMPONENT
#define __SLOW_MOTION_WHILE_SLASHING_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AttackComponent;
class TimeScaler;

class SlowMotionWhileSlashingComponent : public Component {
public:
  explicit SlowMotionWhileSlashingComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSlash(Handle<AttackComponent> slash);
  Handle<AttackComponent> GetSlash() { return m_slash; }
  Handle<const AttackComponent> GetSlash() const { return m_slash; }

  void SetScale(float scale);
  float GetScale() const { return m_scale; }

private:
  Handle<AttackComponent> m_slash;
  float m_scale = 1.f;
  bool m_wasSlashing = false;
  TimeScaler *m_time = nullptr;
};
} // namespace zorynth

#endif // __SLOW_MOTION_WHILE_SLASHING_COMPONENT
