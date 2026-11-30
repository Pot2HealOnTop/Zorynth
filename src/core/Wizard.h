#ifndef __WIZARD
#define __WIZARD

#include "Entity.h"
#include "SpriteComponent.h"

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
  SpriteComponent m_sprite;
};
} // namespace zorynth

#endif // __WIZARD
