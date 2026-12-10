#ifndef __PARTICLE_EFFECT
#define __PARTICLE_EFFECT

#include "assets/DataAsset.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class FieldVisitor;

struct ParticleEffect {
  static constexpr int MaxCount = 64;

  int Count = 8;
  float Speed = 100.f;
  sf::Angle Spread = sf::degrees(360.f);
  sf::Time Lifetime = sf::seconds(0.5f);
  float Drag = 0.f;
  float Size = 4.f;
  sf::Color Color = sf::Color::White;
  float Jitter = 0.f;
  float JitterFrequency = 4.f;
  int ZOrder = 0;

  void Describe(FieldVisitor &visitor);

  bool operator==(const ParticleEffect &) const = default;
};

using ParticleEffectAsset = DataAsset<ParticleEffect>;
} // namespace zorynth

#endif // __PARTICLE_EFFECT
