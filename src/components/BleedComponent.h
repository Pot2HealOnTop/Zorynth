#ifndef __BLEED_COMPONENT
#define __BLEED_COMPONENT

#include "abilities/BleedDamage.h"
#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class HealthComponent;
class Transform;

class BleedComponent : public Component {
public:
  explicit BleedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Start(float damagePerTick);
  bool IsBleeding() const { return m_remaining > sf::Time::Zero; }

  void SetHealth(Handle<HealthComponent> health);
  void SetTransform(Handle<Transform> transform);
  void SetDuration(sf::Time duration);
  void SetTickInterval(sf::Time tickInterval);
  void SetDrip(const AssetHandle<EntityAsset> &drip) { m_drip = drip; }

private:
  void Tick();
  void SpawnDrip();

  Handle<HealthComponent> m_health;
  Handle<Transform> m_transform;
  AssetHandle<EntityAsset> m_drip;
  sf::Time m_duration = sf::seconds(2.f);
  sf::Time m_tickInterval = sf::seconds(0.25f);
  BleedDamage m_tickDamage;
  sf::Time m_remaining = sf::Time::Zero;
  sf::Time m_sinceTick = sf::Time::Zero;
};
} // namespace zorynth

#endif // __BLEED_COMPONENT
