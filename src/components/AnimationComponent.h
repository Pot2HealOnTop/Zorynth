#ifndef __ANIMATION_COMPONENT
#define __ANIMATION_COMPONENT

#include "assets/Animation.h"
#include "components/Component.h"

namespace zorynth {
class SpriteComponent;

class AnimationComponent : public Component {
public:
  // The sprite must belong to the same entity.
  AnimationComponent(Entity &owner, SpriteComponent &sprite);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  // Does nothing if this animation is already the current one: it can be
  // called every frame. Use Restart to start over.
  void Play(const Animation &animation);
  void Restart();
  void Pause();
  void Resume();

  // 1 is the normal speed, 2 is twice as fast, 0 freezes the animation.
  void SetSpeed(float speed);
  float GetSpeed() const;

  void SetReversed(bool isReversed);
  bool IsReversed() const;

  bool IsPaused() const;
  // Only an animation in Once mode can finish.
  bool IsFinished() const;
  int GetCurrentFrame() const;

private:
  int GetCycleLength() const;
  void ApplyFrame();

  SpriteComponent &m_sprite;
  Animation m_animation{};
  float m_elapsedSeconds = 0.f;
  float m_speed = 1.f;
  int m_step = 0;
  bool m_isReversed = false;
  bool m_isPaused = false;
  bool m_isFinished = false;
};
} // namespace zorynth

#endif // __ANIMATION_COMPONENT
