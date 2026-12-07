#ifndef __CAMERA_KICK_ON_DAMAGED_COMPONENT
#define __CAMERA_KICK_ON_DAMAGED_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include <SFML/System/Time.hpp>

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

  void SetZoom(float zoom);
  float GetZoom() const { return m_zoom; }

  void SetShake(float shake);
  float GetShake() const { return m_shake; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

private:
  Handle<HealthComponent> m_health;
  float m_zoom = 0.f;
  float m_shake = 0.f;
  sf::Time m_duration = sf::seconds(0.1f);
  CameraManager *m_cameras = nullptr;
};
} // namespace zorynth

#endif // __CAMERA_KICK_ON_DAMAGED_COMPONENT
