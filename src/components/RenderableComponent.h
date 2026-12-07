#ifndef __RENDERABLE_COMPONENT
#define __RENDERABLE_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderStates.hpp>

namespace zorynth {
class Transform;
class RenderManager;

class RenderableComponent : public Component, public sf::Drawable {
public:
  explicit RenderableComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) final;
  void CleanUp(const GameContext &context) final;

  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetZOrder(int zOrder);
  int GetZOrder() const { return m_zOrder; }

  void SetVisible(bool isVisible) { m_isVisible = isVisible; }
  bool IsVisible() const { return m_isVisible; }

  sf::FloatRect GetWorldBounds() const;

protected:
  virtual void Initialize_impl(const GameContext &context) = 0;
  virtual void CleanUp_impl(const GameContext &context) = 0;

  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

  virtual const sf::Drawable &GetDrawable() const = 0;
  virtual sf::FloatRect GetDrawableBounds() const = 0;
  virtual Handle<const Transform> GetDrawTransform() const;

private:
  friend class RenderManager;

  Handle<Transform> m_transform;
  int m_zOrder = 0;
  bool m_isZOrderDirty = false;
  bool m_isVisible = true;
};
} // namespace zorynth

#endif // __RENDERABLE_COMPONENT
