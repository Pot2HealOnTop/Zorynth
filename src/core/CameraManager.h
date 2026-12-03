#ifndef __CAMERA_MANAGER
#define __CAMERA_MANAGER

#include "core/Camera.h"
#include <SFML/System/Time.hpp>

namespace sf {
class RenderTarget;
}

namespace zorynth {
class CameraManager {
public:
  CameraManager() = default;
  CameraManager(const CameraManager &) = delete;
  CameraManager(CameraManager &&) = delete;
  CameraManager &operator=(const CameraManager &) = delete;
  CameraManager &operator=(CameraManager &&) = delete;
  ~CameraManager() = default;

  void Update(sf::Time elapsed);
  void Apply(sf::RenderTarget &target) const;

  void SetDefaultPose(const CameraPose &pose, sf::Time blendDuration = {});
  const CameraPose &GetDefaultPose() const { return m_defaultPose; }

  bool IsBlending() const { return m_blendDuration > sf::Time::Zero; }

  const Camera &GetCamera() const { return m_camera; }

private:
  const CameraPose &ResolveTargetPose() const;
  void StartBlend(sf::Time duration);

  Camera m_camera{};
  CameraPose m_defaultPose{};
  CameraPose m_blendFrom{};
  sf::Time m_blendElapsed{};
  sf::Time m_blendDuration{};
};
} // namespace zorynth

#endif // __CAMERA_MANAGER
