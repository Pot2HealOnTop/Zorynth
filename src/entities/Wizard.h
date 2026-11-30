#ifndef __WIZARD
#define __WIZARD

#include "components/AnimationComponent.h"
#include "core/Entity.h"
#include "components/SpriteComponent.h"

namespace zorynth {
class Wizard : public Entity {
public:
  // The texture is not owned: it must outlive the entity.
  Wizard(World &world, const sf::Texture &texture, sf::Vector2f position);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  void RegisterComponents() override;

private:
  // Declared before m_animation, which keeps a reference to it.
  SpriteComponent m_sprite;
  AnimationComponent m_animation;
};
} // namespace zorynth

#endif // __WIZARD
