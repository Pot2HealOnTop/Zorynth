#include "assets/ParticleEffect.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::ParticleColor::Describe(FieldVisitor &visitor) {
  visitor.Field("color", Value);
}

void zorynth::ParticleEffect::Describe(FieldVisitor &visitor) {
  visitor.Field("count", Count);
  if (Count <= 0 || Count > MaxCount) {
    Fatal("ParticleEffect::Describe: count must be in [1, MaxCount]");
  }
  visitor.Field("speed", Speed);
  if (Speed < 0.f) {
    Fatal("ParticleEffect::Describe: negative speed");
  }
  visitor.Field("spread", Spread);
  visitor.Field("lifetime", Lifetime);
  if (Lifetime <= sf::Time::Zero) {
    Fatal("ParticleEffect::Describe: lifetime must be positive");
  }
  visitor.Field("drag", Drag);
  if (Drag < 0.f) {
    Fatal("ParticleEffect::Describe: negative drag");
  }
  visitor.Field("size", Size);
  if (Size <= 0.f) {
    Fatal("ParticleEffect::Describe: size must be positive");
  }
  visitor.Field("color", Color);
  visitor.Field("colors", Colors, ColorCount);
  visitor.Field("emit_radius", EmitRadius);
  if (EmitRadius < 0.f) {
    Fatal("ParticleEffect::Describe: negative emit radius");
  }
  visitor.Field("jitter", Jitter);
  if (Jitter < 0.f) {
    Fatal("ParticleEffect::Describe: negative jitter");
  }
  visitor.Field("jitter_frequency", JitterFrequency);
  if (JitterFrequency < 0.f) {
    Fatal("ParticleEffect::Describe: negative jitter frequency");
  }
  visitor.Field("z_order", ZOrder);
}
