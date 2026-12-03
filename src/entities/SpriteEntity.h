#ifndef __SPRITE_ENTITY
#define __SPRITE_ENTITY

#include "components/SpriteComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Handle.h"

namespace zorynth {
class SpriteEntity : public Entity {
public:
  SpriteEntity(World &world, const sf::Texture &texture);
  SpriteEntity(World &world, const sf::Texture &&texture) = delete;
  SpriteEntity(World &world, const sf::Texture &texture, sf::IntRect area);
  SpriteEntity(World &world, const sf::Texture &&texture,
               sf::IntRect area) = delete;

  Handle<Transform> GetTransform() { return m_transform.GetHandle(); }
  Handle<SpriteComponent> GetSprite() { return m_sprite.GetHandle(); }

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  OwningHandle<Transform> m_transform;
  OwningHandle<SpriteComponent> m_sprite;
};
} // namespace zorynth

#endif // __SPRITE_ENTITY
