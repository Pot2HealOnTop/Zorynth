#ifndef __CAMERA
#define __CAMERA

#include <SFML/Graphics/View.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class RenderTarget;
}

namespace zorynth {
struct CameraPose {
  sf::Vector2f Position{};
  sf::Angle Rotation = sf::Angle::Zero;
  float Zoom = 1.f;
};

CameraPose Lerp(const CameraPose &from, const CameraPose &to, float t);

class Camera {
public:
  void SetPose(const CameraPose &pose);
  const CameraPose &GetPose() const { return m_pose; }

  void SetPosition(sf::Vector2f position) { m_pose.Position = position; }
  sf::Vector2f GetPosition() const { return m_pose.Position; }

  void SetRotation(sf::Angle rotation) { m_pose.Rotation = rotation; }
  sf::Angle GetRotation() const { return m_pose.Rotation; }

  void SetZoom(float zoom);
  float GetZoom() const { return m_pose.Zoom; }

  sf::View MakeView(sf::Vector2f targetSize) const;
  void Apply(sf::RenderTarget &target) const;

private:
  CameraPose m_pose{};
};
} // namespace zorynth

#endif // __CAMERA
