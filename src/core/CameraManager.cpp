#include "core/CameraManager.h"
#include "components/VirtualPoseComponent.h"
#include "core/Fatal.h"

void zorynth::CameraManager::Register(Handle<VirtualPoseComponent> virtualPose) {
  if (!virtualPose.IsValid()) {
    Fatal("CameraManager::Register: invalid virtual pose");
  }
  if (m_virtualPoseCount >= MaxVirtualPoses) {
    Fatal("CameraManager::Register: virtual pose capacity exceeded");
  }
  for (std::size_t index = 0; index < m_virtualPoseCount; index++) {
    if (m_virtualPoses[index] == virtualPose) {
      Fatal("CameraManager::Register: virtual pose already registered");
    }
  }
  m_virtualPoses[m_virtualPoseCount] = virtualPose;
  m_virtualPoseCount++;
}

void zorynth::CameraManager::Unregister(
    Handle<const VirtualPoseComponent> virtualPose) {
  for (std::size_t index = 0; index < m_virtualPoseCount; index++) {
    if (m_virtualPoses[index] == virtualPose) {
      for (std::size_t next = index + 1; next < m_virtualPoseCount; next++) {
        m_virtualPoses[next - 1] = m_virtualPoses[next];
      }
      m_virtualPoseCount--;
      m_virtualPoses[m_virtualPoseCount].Reset();
      return;
    }
  }
  Fatal("CameraManager::Unregister: virtual pose not registered");
}

void zorynth::CameraManager::Update(sf::Time elapsed) {
  const Handle<VirtualPoseComponent> best = FindHighestPriority();
  if (!(best == m_active)) {
    if (m_hasActive) {
      StartBlend(m_switchBlendDuration);
    }
    m_active = best;
    m_hasActive = best.IsValid();
  }

  const CameraPose target = ResolveTargetPose();
  if (!IsBlending()) {
    m_camera.SetPose(target);
    return;
  }

  m_blendElapsed += elapsed;
  if (m_blendElapsed >= m_blendDuration) {
    m_blendDuration = sf::Time::Zero;
    m_camera.SetPose(target);
    return;
  }
  const float t = m_blendElapsed / m_blendDuration;
  m_camera.SetPose(Lerp(m_blendFrom, target, t * t * (3.f - 2.f * t)));
}

void zorynth::CameraManager::Apply(sf::RenderTarget &target) const {
  m_camera.Apply(target);
}

void zorynth::CameraManager::SetDefaultPose(const CameraPose &pose,
                                            sf::Time blendDuration) {
  m_defaultPose = pose;
  if (!m_hasActive) {
    StartBlend(blendDuration);
  }
}

void zorynth::CameraManager::SetBlendDuration(sf::Time duration) {
  if (duration < sf::Time::Zero) {
    Fatal("CameraManager::SetBlendDuration: negative duration");
  }
  m_switchBlendDuration = duration;
}

zorynth::Handle<zorynth::VirtualPoseComponent>
zorynth::CameraManager::FindHighestPriority() const {
  Handle<VirtualPoseComponent> best{};
  for (std::size_t index = 0; index < m_virtualPoseCount; index++) {
    const Handle<VirtualPoseComponent> &candidate = m_virtualPoses[index];
    if (!candidate.IsValid()) {
      continue;
    }
    if (!best.IsValid() ||
        candidate.Get().GetPriority() >= best.Get().GetPriority()) {
      best = candidate;
    }
  }
  return best;
}

zorynth::CameraPose zorynth::CameraManager::ResolveTargetPose() const {
  return m_active.IsValid() ? m_active.Get().GetPose() : m_defaultPose;
}

void zorynth::CameraManager::StartBlend(sf::Time duration) {
  m_blendFrom = m_camera.GetPose();
  m_blendElapsed = sf::Time::Zero;
  m_blendDuration = duration > sf::Time::Zero ? duration : sf::Time::Zero;
}
