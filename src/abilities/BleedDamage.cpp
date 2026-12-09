#include "abilities/BleedDamage.h"
#include "components/BleedComponent.h"
#include "core/Entity.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, BleedDamage);

zorynth::Handle<zorynth::DamageOverTimeComponent>
zorynth::BleedDamage::FindOrAddEffect(Entity &target) {
  const Handle<BleedComponent> bleed = target.GetComponent<BleedComponent>();
  return bleed.IsValid() ? bleed : target.AddComponent<BleedComponent>();
}
