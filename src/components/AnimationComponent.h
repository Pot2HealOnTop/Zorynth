#ifndef __ANIMATION_COMPONENT
#define __ANIMATION_COMPONENT

#include "assets/Animation.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class SpriteComponent;

class AnimationComponent : public Component {
public:
  explicit AnimationComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSprite(Handle<SpriteComponent> sprite);
  Handle<SpriteComponent> GetSprite() { return m_sprite; }
  Handle<const SpriteComponent> GetSprite() const { return m_sprite; }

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
  static bool HasValidDurations(const Animation &animation);
  static bool IsFirstCellInSheet(const Animation &animation);
  static bool HasEnoughCells(const Animation &animation);
  static bool IsValidAnimation(const Animation &animation);
  static sf::Vector2i GetSheetGridSize(const Animation &animation);
  static int GetFirstCellIndex(const Animation &animation);
  sf::Time GetCurrentFrameDuration() const;
  void AdvanceStep();
  int GetCycleLength() const;
  void ApplyFrame();

  Handle<SpriteComponent> m_sprite;
  Animation m_animation{};
  sf::Time m_elapsed = sf::Time::Zero;
  float m_speed = 1.f;
  int m_step = 0;
  bool m_isReversed = false;
  bool m_isPaused = false;
  bool m_isFinished = false;
};
} // namespace zorynth

#endif // __ANIMATION_COMPONENT
