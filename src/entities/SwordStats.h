#ifndef __SWORD_STATS
#define __SWORD_STATS

#include "assets/DataAsset.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <cstdint>

namespace zorynth {
class FieldVisitor;

struct SwordStats {
  sf::IntRect Area{};
  float TexelSize = 3.f;
  float HiltGap = 8.f;
  float DamageAmount = 10.f;
  sf::Time Cooldown = sf::seconds(1.f);
  sf::Time SlashDuration = sf::seconds(0.2f);
  sf::Angle SlashMinArc = sf::degrees(90.f);
  sf::Angle SlashMaxArc = sf::degrees(180.f);
  sf::Angle SlashMargin = sf::degrees(20.f);
  sf::Angle OrbitSpeed = sf::degrees(180.f);
  sf::Color TrailColor = sf::Color::White;
  std::uint32_t TargetMask = 0;

  void Describe(FieldVisitor &visitor);
};

using SwordStatsAsset = DataAsset<SwordStats>;
} // namespace zorynth

#endif // __SWORD_STATS
