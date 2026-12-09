#include "abilities/BurnDamage.h"
#include "components/BurnComponent.h"
#include "core/Entity.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, BurnDamage);

zorynth::Handle<zorynth::DamageOverTimeComponent>
zorynth::BurnDamage::FindOrAddEffect(Entity &target) {
  const Handle<BurnComponent> burn = target.GetComponent<BurnComponent>();
  return burn.IsValid() ? burn : target.AddComponent<BurnComponent>();
}
