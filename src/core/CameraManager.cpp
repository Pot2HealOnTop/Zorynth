#include "core/CameraManager.h"

void zorynth::CameraManager::Update(sf::Time elapsed) {
  const CameraPose &target = ResolveTargetPose();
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
  StartBlend(blendDuration);
}

const zorynth::CameraPose &zorynth::CameraManager::ResolveTargetPose() const {
  return m_defaultPose;
}

void zorynth::CameraManager::StartBlend(sf::Time duration) {
  m_blendFrom = m_camera.GetPose();
  m_blendElapsed = sf::Time::Zero;
  m_blendDuration = duration > sf::Time::Zero ? duration : sf::Time::Zero;
}
