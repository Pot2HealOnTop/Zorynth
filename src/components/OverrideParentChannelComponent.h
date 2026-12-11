#ifndef __OVERRIDE_PARENT_CHANNEL_COMPONENT
#define __OVERRIDE_PARENT_CHANNEL_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "physics/CollisionChannel.h"

namespace zorynth {
class ColliderComponent;
class Transform;

class OverrideParentChannelComponent : public Component {
public:
  explicit OverrideParentChannelComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  void SetChannel(physics::CollisionChannel channel) { m_channel = channel; }
  physics::CollisionChannel GetChannel() const { return m_channel; }

private:
  Handle<ColliderComponent> FindParentCollider();

  Handle<Transform> m_transform;
  physics::CollisionChannel m_channel = physics::CollisionChannel::Enemy;
  Handle<ColliderComponent> m_collider;
  physics::CollisionChannel m_originalChannel =
      physics::CollisionChannel::Enemy;
};
} // namespace zorynth

#endif // __OVERRIDE_PARENT_CHANNEL_COMPONENT
