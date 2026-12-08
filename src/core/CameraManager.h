#ifndef __CAMERA_MANAGER
#define __CAMERA_MANAGER

#include "assets/CameraShake.h"
#include "core/Camera.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>
#include <cstddef>

namespace zorynth {
class VirtualPoseComponent;

class CameraManager {
public:
  static constexpr std::size_t MaxVirtualPoses = 16;

  CameraManager() = default;
  CameraManager(const CameraManager &) = delete;
  CameraManager(CameraManager &&) = delete;
  CameraManager &operator=(const CameraManager &) = delete;
  CameraManager &operator=(CameraManager &&) = delete;
  ~CameraManager() = default;

  void Register(Handle<VirtualPoseComponent> virtualPose);
  void Unregister(Handle<const VirtualPoseComponent> virtualPose);

  void Update(sf::Time elapsed);

  void SetDefaultPose(const CameraPose &pose, sf::Time blendDuration = {});
  const CameraPose &GetDefaultPose() const { return m_defaultPose; }

  void SetBlendDuration(sf::Time duration);
  sf::Time GetBlendDuration() const { return m_switchBlendDuration; }

  bool IsBlending() const { return m_blendDuration > sf::Time::Zero; }

  void Kick(float zoom, float shake, sf::Time duration);
  void Shake(const CameraShake &shake);
  bool IsShaking() const { return m_shakeElapsed < m_shake.Duration; }

  Handle<const VirtualPoseComponent> GetActive() const { return m_active; }
  const Camera &GetCamera() const { return m_camera; }

private:
  Handle<VirtualPoseComponent> FindHighestPriority() const;
  CameraPose ResolveTargetPose() const;
  CameraPose ResolveBlendedPose(sf::Time elapsed);
  void ApplyShake(CameraPose &pose, sf::Time elapsed);
  void StartBlend(sf::Time duration);

  Camera m_camera{};
  CameraPose m_defaultPose{};

  Handle<VirtualPoseComponent> m_virtualPoses[MaxVirtualPoses]{};
  std::size_t m_virtualPoseCount = 0;
  Handle<VirtualPoseComponent> m_active{};
  bool m_hasActive = false;
  sf::Time m_switchBlendDuration = sf::seconds(0.5f);

  CameraPose m_blendFrom{};
  sf::Time m_blendElapsed{};
  sf::Time m_blendDuration{};

  CameraShake m_shake{};
  sf::Time m_shakeElapsed = m_shake.Duration;
};
} // namespace zorynth

#endif // __CAMERA_MANAGER
