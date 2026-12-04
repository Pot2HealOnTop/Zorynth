#ifndef __ANIMATION
#define __ANIMATION

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
enum class AnimationMode { Once, Loop, PingPong };

struct Animation {
  AssetHandle<TextureAsset> Texture;
  sf::Vector2i FrameSize{};
  sf::Vector2i FirstCell{};
  int FrameCount = 1;
  sf::Time FrameDuration = sf::milliseconds(100);
  AnimationMode Mode = AnimationMode::Loop;

  bool operator==(const Animation &) const = default;
};
} // namespace zorynth

#endif // __ANIMATION
