#include "components/VirtualPoseComponent.h"
#include "components/Transform.h"
#include "core/CameraManager.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

namespace {
const zorynth::ComponentRegistration<zorynth::VirtualPoseComponent>
    Registration("VirtualPoseComponent");
} // namespace

zorynth::VirtualPoseComponent::VirtualPoseComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::VirtualPoseComponent::SetTransform(
    Handle<const Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("VirtualPoseComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::VirtualPoseComponent::Initialize(const GameContext &context) {
  context.Cameras.Register(HandleOf(*this));
}

void zorynth::VirtualPoseComponent::Update(const GameContext &) {}

void zorynth::VirtualPoseComponent::CleanUp(const GameContext &context) {
  context.Cameras.Unregister(HandleOf(*this));
}

void zorynth::VirtualPoseComponent::SetZoom(float zoom) {
  if (zoom <= 0.f) {
    Fatal("VirtualPoseComponent::SetZoom: zoom must be positive");
  }
  m_zoom = zoom;
}

zorynth::CameraPose zorynth::VirtualPoseComponent::GetPose() const {
  CameraPose pose{};
  if (m_transform.IsValid()) {
    pose.Position = m_transform.Get().GetPosition();
    pose.Rotation = m_transform.Get().GetRotation();
  }
  pose.Zoom = m_zoom;
  return pose;
}

void zorynth::VirtualPoseComponent::Describe(FieldVisitor &visitor) {
  Handle<const Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("priority", m_priority);
  float zoom = m_zoom;
  visitor.Field("zoom", zoom);
  SetZoom(zoom);
}
