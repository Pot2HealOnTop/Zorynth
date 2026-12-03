#include "components/VirtualPoseComponent.h"
#include "components/Transform.h"
#include "core/CameraManager.h"
#include "core/Fatal.h"
#include "core/GameContext.h"

zorynth::VirtualPoseComponent::VirtualPoseComponent(
    Handle<Entity> owner, Handle<const Transform> transform)
    : Component(owner), m_transform(transform) {}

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
