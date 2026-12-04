#ifndef __SLASH_COMPONENT
#define __SLASH_COMPONENT

#include "abilities/Damage.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <memory>

namespace zorynth {
class OrbitComponent;
class RenderableComponent;
class TargetSensorComponent;

class SlashComponent : public Component {
public:
  SlashComponent(Handle<Entity> owner, Handle<TargetSensorComponent> sensor,
                 Handle<OrbitComponent> orbit,
                 Handle<RenderableComponent> visual,
                 std::unique_ptr<Damage> damage);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void SetCooldown(sf::Time cooldown);
  sf::Time GetCooldown() const { return m_cooldown; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

  void SetArcLimits(sf::Angle minArc, sf::Angle maxArc);
  sf::Angle GetMinArc() const { return m_minArc; }
  sf::Angle GetMaxArc() const { return m_maxArc; }

  void SetMargin(sf::Angle margin);
  sf::Angle GetMargin() const { return m_margin; }

  bool IsSlashing() const { return m_isSlashing; }
  sf::Angle GetStartAngle() const { return m_startAngle; }
  sf::Angle GetArc() const { return m_arc; }
  sf::Angle GetSweptArc() const;

private:
  void Start(sf::Angle startAngle, sf::Angle arc);
  void Finish();
  void HitTargetsInArc();
  void SetVisualVisible(bool isVisible);

  Handle<TargetSensorComponent> m_sensor;
  Handle<OrbitComponent> m_orbit;
  Handle<RenderableComponent> m_visual;
  std::unique_ptr<Damage> m_damage;
  sf::Time m_cooldown = sf::seconds(1.f);
  sf::Time m_duration = sf::seconds(0.2f);
  sf::Angle m_minArc = sf::degrees(90.f);
  sf::Angle m_maxArc = sf::degrees(180.f);
  sf::Angle m_margin = sf::degrees(20.f);
  sf::Angle m_arc = sf::Angle::Zero;
  sf::Time m_cooldownElapsed = sf::Time::Zero;
  sf::Time m_slashElapsed = sf::Time::Zero;
  sf::Angle m_startAngle = sf::Angle::Zero;
  bool m_isSlashing = false;
};
} // namespace zorynth

#endif // __SLASH_COMPONENT
