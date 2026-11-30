#ifndef __RENDERABLE_COMPONENT
#define __RENDERABLE_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/RenderStates.hpp>

namespace zorynth {
class Transform;

class RenderableComponent : public Component, public sf::Drawable {
public:
  RenderableComponent(Handle<Entity> owner, Handle<Transform> transform);

  void Render(sf::RenderTarget &target) const final;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

protected:
  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

  virtual const sf::Drawable &GetDrawable() const = 0;

private:
  Handle<Transform> m_transform;
};
} // namespace zorynth

#endif // __RENDERABLE_COMPONENT
