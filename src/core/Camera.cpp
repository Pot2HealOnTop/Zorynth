#include "core/Camera.h"
#include "core/Fatal.h"
#include <SFML/Graphics/RenderTarget.hpp>

zorynth::CameraPose zorynth::Lerp(const CameraPose &from, const CameraPose &to,
                                  float t) {
  CameraPose pose{};
  pose.Position = from.Position + (to.Position - from.Position) * t;
  pose.Rotation =
      from.Rotation + (to.Rotation - from.Rotation).wrapSigned() * t;
  pose.Zoom = from.Zoom + (to.Zoom - from.Zoom) * t;
  return pose;
}

void zorynth::Camera::SetPose(const CameraPose &pose) {
  SetZoom(pose.Zoom);
  m_pose = pose;
}

void zorynth::Camera::SetZoom(float zoom) {
  if (zoom <= 0.f) {
    Fatal("Camera::SetZoom: zoom must be positive");
  }
  m_pose.Zoom = zoom;
}

sf::View zorynth::Camera::MakeView(sf::Vector2f targetSize) const {
  sf::View view(m_pose.Position, targetSize / m_pose.Zoom);
  view.setRotation(m_pose.Rotation);
  return view;
}

void zorynth::Camera::Apply(sf::RenderTarget &target) const {
  target.setView(MakeView(sf::Vector2f(target.getSize())));
}
