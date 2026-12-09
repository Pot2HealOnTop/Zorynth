#ifndef __CAMERA_KICK_ON_DAMAGED_COMPONENT
#define __CAMERA_KICK_ON_DAMAGED_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/CameraShake.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include <utility>

namespace zorynth {
class CameraManager;

class CameraKickOnDamagedComponent : public Component, public IHealthListener {
public:
  explicit CameraKickOnDamagedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetShake(AssetHandle<CameraShakeAsset> shake) {
    m_shake = std::move(shake);
  }
  const AssetHandle<CameraShakeAsset> &GetShake() const { return m_shake; }

  void SetIgnoreBleed(bool isIgnoringBleed) {
    m_isIgnoringBleed = isIgnoringBleed;
  }
  bool IsIgnoringBleed() const { return m_isIgnoringBleed; }

private:
  Handle<HealthComponent> m_health;
  AssetHandle<CameraShakeAsset> m_shake;
  CameraManager *m_cameras = nullptr;
  bool m_isIgnoringBleed = false;
};
} // namespace zorynth

#endif // __CAMERA_KICK_ON_DAMAGED_COMPONENT
