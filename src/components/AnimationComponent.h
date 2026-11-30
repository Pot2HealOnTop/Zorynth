#ifndef __ANIMATION_COMPONENT
#define __ANIMATION_COMPONENT

#include "assets/Animation.h"
#include "components/Component.h"

namespace zorynth {
class SpriteComponent;

class AnimationComponent : public Component {
public:
  AnimationComponent(Entity &owner, SpriteComponent &sprite);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void Play(const Animation &animation);
  void Restart();
  void Pause();
  void Resume();

  void SetSpeed(float speed);
  float GetSpeed() const;

  void SetReversed(bool isReversed);
  bool IsReversed() const;

  bool IsPaused() const;
  bool IsFinished() const;
  int GetCurrentFrame() const;

private:
  static bool HasValidSettings(const Animation &animation);
  static bool IsFirstCellInSheet(const Animation &animation);
  static bool HasEnoughCells(const Animation &animation);
  static bool IsValidAnimation(const Animation &animation);
  static sf::Vector2i GetSheetGridSize(const Animation &animation);
  static int GetFirstCellIndex(const Animation &animation);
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
