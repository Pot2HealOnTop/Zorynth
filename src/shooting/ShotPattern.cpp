#include "shooting/ShotPattern.h"

zorynth::ShotPattern::ShotPattern() = default;

zorynth::ShotPattern::~ShotPattern() = default;

sf::Time zorynth::ShotPattern::ComputeDuration() const {
  sf::Time duration = sf::Time::Zero;
  for (int index = 0; index < GetShotCount(); index++) {
    const sf::Time shotTime = ComputeShotTime(index);
    if (shotTime > duration) {
      duration = shotTime;
    }
  }
  return duration;
}
