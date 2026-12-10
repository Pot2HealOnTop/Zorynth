#ifndef __UPGRADE_DROP_MANAGER_COMPONENT
#define __UPGRADE_DROP_MANAGER_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class UpgradeDropManagerComponent : public Component {
public:
  static constexpr int KillRollInterval = 7;
  static constexpr int GuaranteedDropKills = 50;
  static constexpr int DropChanceDenominator = 25;

  explicit UpgradeDropManagerComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void RegisterEnemyKill(sf::Vector2f position);

private:
  void SpawnDrop(sf::Vector2f position);

  AssetHandle<EntityAsset> m_drop;
  int m_killsSinceDrop = 0;
};
} // namespace zorynth

#endif // __UPGRADE_DROP_MANAGER_COMPONENT
