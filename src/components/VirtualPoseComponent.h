#ifndef __VIRTUAL_POSE_COMPONENT
#define __VIRTUAL_POSE_COMPONENT

#include "core/Camera.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class Transform;

class VirtualPoseComponent : public Component {
public:
  explicit VirtualPoseComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<const Transform> transform);
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetPriority(int priority) { m_priority = priority; }
  int GetPriority() const { return m_priority; }

  void SetZoom(float zoom);
  float GetZoom() const { return m_zoom; }

  CameraPose GetPose() const;

private:
  Handle<const Transform> m_transform;
  int m_priority = 0;
  float m_zoom = 1.f;
};
} // namespace zorynth

#endif // __VIRTUAL_POSE_COMPONENT
