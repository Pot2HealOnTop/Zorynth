#include "assets/TextScroll.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::TextScroll::Describe(FieldVisitor &visitor) {
  visitor.Field("direction", Direction);
  if (Direction == sf::Vector2f{}) {
    Fatal("TextScroll::Describe: direction must not be zero");
  }
  Direction = Direction.normalized();
  visitor.Field("speed", Speed);
  if (Speed <= 0.f) {
    Fatal("TextScroll::Describe: speed must be positive");
  }
  visitor.Field("start_pause", StartPause);
  if (StartPause < sf::Time::Zero) {
    Fatal("TextScroll::Describe: negative start pause");
  }
  visitor.Field("end_pause", EndPause);
  if (EndPause < sf::Time::Zero) {
    Fatal("TextScroll::Describe: negative end pause");
  }
}
