#ifndef __CAMERA_SHAKE
#define __CAMERA_SHAKE

#include "assets/DataAsset.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class FieldVisitor;

struct CameraShake {
  float Zoom = 0.f;
  float Amplitude = 0.f;
  float Frequency = 10.f;
  sf::Time Duration = sf::seconds(0.1f);

  void Describe(FieldVisitor &visitor);

  bool operator==(const CameraShake &) const = default;
};

using CameraShakeAsset = DataAsset<CameraShake>;
} // namespace zorynth

#endif // __CAMERA_SHAKE
