#ifndef __TEXT_SCROLL
#define __TEXT_SCROLL

#include "assets/DataAsset.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class FieldVisitor;

struct TextScroll {
  sf::Vector2f Direction{1.f, 0.f};
  float Speed = 30.f;
  sf::Time StartPause = sf::seconds(1.f);
  sf::Time EndPause = sf::seconds(1.f);

  void Describe(FieldVisitor &visitor);

  bool operator==(const TextScroll &) const = default;
};

using TextScrollAsset = DataAsset<TextScroll>;
} // namespace zorynth

#endif // __TEXT_SCROLL
