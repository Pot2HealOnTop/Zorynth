#ifndef __SWORD
#define __SWORD

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "components/OrbitComponent.h"
#include "components/SlashComponent.h"
#include "components/SlashTrailComponent.h"
#include "components/SpriteComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Handle.h"
#include "entities/SwordStats.h"

namespace zorynth {
class Sword : public Entity {
public:
  Sword(World &world, const AssetHandle<TextureAsset> &texture,
        const SwordStats &stats);

  void Attach(Handle<Transform> holder);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  OwningHandle<Transform> m_pivot;
  OwningHandle<Transform> m_blade;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<OrbitComponent> m_orbit;
  OwningHandle<TargetSensorComponent> m_sensor;
  OwningHandle<SlashComponent> m_slash;
  OwningHandle<SlashTrailComponent> m_trail;
};
} // namespace zorynth

#endif // __SWORD
