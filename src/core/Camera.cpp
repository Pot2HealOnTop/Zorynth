#include "core/Camera.h"
#include "core/Fatal.h"
#include <SFML/Graphics/RenderTarget.hpp>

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
