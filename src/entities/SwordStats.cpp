#include "entities/SwordStats.h"
#include "core/FieldVisitor.h"
#include "physics/CollisionChannel.h"

void zorynth::SwordStats::Describe(FieldVisitor &visitor) {
  visitor.Field("area", Area);
  visitor.Field("texel_size", TexelSize);
  visitor.Field("hilt_gap", HiltGap);
  visitor.Field("damage_amount", DamageAmount);
  visitor.Field("cooldown", Cooldown);
  visitor.Field("slash_duration", SlashDuration);
  visitor.Field("slash_min_arc", SlashMinArc);
  visitor.Field("slash_max_arc", SlashMaxArc);
  visitor.Field("slash_margin", SlashMargin);
  visitor.Field("orbit_speed", OrbitSpeed);
  visitor.Field("trail_color", TrailColor);
  visitor.Field("target_channels", TargetMask, physics::CollisionChannelNames);
}
