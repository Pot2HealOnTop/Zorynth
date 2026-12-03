#ifndef __CAMERA_FOLLOWER
#define __CAMERA_FOLLOWER

#include "components/FollowTargetComponent.h"
#include "components/Transform.h"
#include "components/VirtualPoseComponent.h"
#include "core/Entity.h"
#include "core/Handle.h"

namespace zorynth {
class CameraFollower : public Entity {
public:
  explicit CameraFollower(World &world);

  void SetTarget(Handle<const Transform> target);
  void SetPriority(int priority);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  OwningHandle<Transform> m_transform;
  OwningHandle<FollowTargetComponent> m_follow;
  OwningHandle<VirtualPoseComponent> m_virtualPose;
};
} // namespace zorynth

#endif // __CAMERA_FOLLOWER
