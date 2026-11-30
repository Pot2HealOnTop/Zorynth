#ifndef __ANIMATION
#define __ANIMATION

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class Texture;
}

namespace zorynth {
enum class AnimationMode { Once, Loop, PingPong };

struct Animation {
  // The texture is not owned: it must outlive the animation.
  const sf::Texture *Texture = nullptr;
  sf::Vector2i FrameSize{};
  // Column and row of the first frame. Frames are read from left to right,
  // then continue on the next row.
  sf::Vector2i FirstCell{};
  int FrameCount = 1;
  sf::Time FrameDuration = sf::milliseconds(100);
  AnimationMode Mode = AnimationMode::Loop;

  bool operator==(const Animation &) const = default;
};
} // namespace zorynth

#endif // __ANIMATION
