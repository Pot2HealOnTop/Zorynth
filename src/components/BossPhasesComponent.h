#ifndef __BOSS_PHASES_COMPONENT
#define __BOSS_PHASES_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class Transform;

struct BossPhase {
  AssetHandle<EntityAsset> PhaseEntity;
  float UntilHealthRatio = 0.f;

  void Describe(FieldVisitor &visitor);
};

class BossPhasesComponent : public Component, public IHealthListener {
public:
  static constexpr int MaxPhases = 6;
  static constexpr int NoPhase = -1;

  explicit BossPhasesComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  void SetParent(Handle<Transform> parent);
  Handle<Transform> GetParent() { return m_parent; }
  void SetTarget(Handle<const Transform> target);
  Handle<const Transform> GetTarget() const { return m_target; }
  int GetPhaseCount() const { return m_phaseCount; }
  int GetPhaseIndex() const { return m_phaseIndex; }
  Handle<Entity> GetPhaseEntity() { return m_phaseEntity; }

private:
  bool HasDecreasingRatios() const;
  bool IsLastPhase() const { return m_phaseIndex == m_phaseCount - 1; }
  void StartPhase(int index);
  void EndPhaseEntity();

  Handle<HealthComponent> m_health;
  Handle<Transform> m_parent;
  Handle<const Transform> m_target;
  BossPhase m_phases[MaxPhases]{};
  int m_phaseCount = 0;
  int m_phaseIndex = NoPhase;
  Handle<Entity> m_phaseEntity;
  bool m_isPhaseOver = false;
};
} // namespace zorynth

#endif // __BOSS_PHASES_COMPONENT
