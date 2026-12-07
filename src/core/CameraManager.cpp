#include "core/CameraManager.h"
#include "components/VirtualPoseComponent.h"
#include "core/Fatal.h"
#include <cmath>

namespace {
constexpr float ShakeFrequencyX = 63.f;
constexpr float ShakeFrequencyY = 51.f;
} // namespace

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

  CameraPose pose = ResolveBlendedPose(elapsed);
  ApplyKick(pose, elapsed);
  m_camera.SetPose(pose);
}

void zorynth::CameraManager::Kick(float zoom, float shake, sf::Time duration) {
  if (zoom < 0.f || shake < 0.f || duration <= sf::Time::Zero) {
    Fatal("CameraManager::Kick: zoom, shake and duration must be positive");
  }
  const bool isStronger =
      !IsKicking() || zoom + shake >= m_kickZoom + m_kickShake;
  if (!isStronger) {
    return;
  }
  m_kickZoom = zoom;
  m_kickShake = shake;
  m_kickElapsed = sf::Time::Zero;
  m_kickDuration = duration;
}

void zorynth::CameraManager::ApplyKick(CameraPose &pose, sf::Time elapsed) {
  if (!IsKicking()) {
    return;
  }
  m_kickElapsed += elapsed;
  const float fade = 1.f - std::fmin(1.f, m_kickElapsed / m_kickDuration);
  const float seconds = m_kickElapsed.asSeconds();
  pose.Zoom *= 1.f + m_kickZoom * fade;
  pose.Position += sf::Vector2f(std::sin(seconds * ShakeFrequencyX),
                                std::cos(seconds * ShakeFrequencyY)) *
                   (m_kickShake * fade);
}

zorynth::CameraPose
zorynth::CameraManager::ResolveBlendedPose(sf::Time elapsed) {
  const CameraPose target = ResolveTargetPose();
  if (!IsBlending()) {
    return target;
  }
  m_blendElapsed += elapsed;
  if (m_blendElapsed >= m_blendDuration) {
    m_blendDuration = sf::Time::Zero;
    return target;
  }
  const float t = m_blendElapsed / m_blendDuration;
  return Lerp(m_blendFrom, target, t * t * (3.f - 2.f * t));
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
