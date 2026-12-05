#include "entities/CameraFollower.h"

zorynth::CameraFollower::CameraFollower(World &world)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_follow(CreateComponent<FollowTargetComponent>()),
      m_virtualPose(CreateComponent<VirtualPoseComponent>()) {
  m_follow->SetTransform(m_transform.GetHandle());
  m_virtualPose->SetTransform(m_transform.GetHandle());
}

void zorynth::CameraFollower::SetTarget(Handle<const Transform> target) {
  m_follow->SetTarget(target);
}

void zorynth::CameraFollower::SetPriority(int priority) {
  m_virtualPose->SetPriority(priority);
}

void zorynth::CameraFollower::Initialize_impl(const GameContext &) {}

void zorynth::CameraFollower::Update_impl(const GameContext &) {}

void zorynth::CameraFollower::CleanUp_impl(const GameContext &) {}
