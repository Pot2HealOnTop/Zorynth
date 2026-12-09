#ifndef __LAUNCH_SLASH_WAVE_ON_ATTACK_COMPONENT
#define __LAUNCH_SLASH_WAVE_ON_ATTACK_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AttackComponent;
class Transform;

class LaunchSlashWaveOnAttackComponent : public Component {
public:
  explicit LaunchSlashWaveOnAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetAttack(Handle<AttackComponent> attack);
  void SetTransform(Handle<Transform> transform);

private:
  void Launch();
  Transform &GetWielder();

  Handle<AttackComponent> m_attack;
  Handle<Transform> m_transform;
  AssetHandle<EntityAsset> m_wave;
  bool m_wasAttacking = false;
};
} // namespace zorynth

#endif // __LAUNCH_SLASH_WAVE_ON_ATTACK_COMPONENT
