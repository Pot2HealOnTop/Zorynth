#ifndef __ANIMATION
#define __ANIMATION

#include "assets/AssetHandle.h"
#include "assets/DataAsset.h"
#include "assets/TextureAsset.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class FieldVisitor;

enum class AnimationMode { Once, Loop, PingPong };

struct Animation {
  static constexpr int MaxFrames = 16;

  AssetHandle<TextureAsset> Texture;
  sf::Vector2i FrameSize{};
  sf::Vector2i FirstCell{};
  int FrameCount = 1;
  sf::Time FrameDuration = sf::milliseconds(100);
  sf::Time FrameDurations[MaxFrames]{};
  AnimationMode Mode = AnimationMode::Loop;

  sf::Time GetFrameDuration(int frame) const {
    const bool hasOwnDuration =
        frame < MaxFrames && FrameDurations[frame] > sf::Time::Zero;
    return hasOwnDuration ? FrameDurations[frame] : FrameDuration;
  }

  void Describe(FieldVisitor &visitor);

  bool operator==(const Animation &) const = default;
};

using AnimationAsset = DataAsset<Animation>;
} // namespace zorynth

#endif // __ANIMATION
