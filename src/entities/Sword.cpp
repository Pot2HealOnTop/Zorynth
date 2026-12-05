#include "entities/Sword.h"
#include "abilities/DirectDamage.h"

namespace {
constexpr int BladeZOrder = 2;
constexpr int TrailZOrder = 1;
constexpr float TrailStartRatio = 0.4f;
const sf::Angle BladeFacing = sf::degrees(90.f);
} // namespace

zorynth::Sword::Sword(World &world, const AssetHandle<TextureAsset> &texture,
                      const SwordStats &stats)
    : Entity(world), m_pivot(CreateComponent<Transform>()),
      m_blade(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()),
      m_orbit(CreateComponent<OrbitComponent>()),
      m_sensor(CreateComponent<TargetSensorComponent>()),
      m_slash(CreateComponent<SlashComponent>()),
      m_trail(CreateComponent<SlashTrailComponent>(m_pivot.GetHandle(),
                                                   m_slash.GetHandle())) {
  const float bladeLength =
      static_cast<float>(stats.Area.size.y) * stats.TexelSize;
  m_blade->SetParent(m_pivot.GetHandle(), false);
  m_sprite->SetTransform(m_blade.GetHandle());
  m_sprite->SetTexture(texture, stats.Area);
  m_sprite->SetTexelSize(stats.TexelSize);
  m_sprite->SetZOrder(BladeZOrder);
  m_orbit->SetTransform(m_blade.GetHandle());
  m_orbit->SetRadius(stats.HiltGap + bladeLength / 2.f);
  m_orbit->SetFacingOffset(BladeFacing);
  m_orbit->SetAngularSpeed(stats.OrbitSpeed);
  m_sensor->SetTransform(m_pivot.GetHandle());
  m_sensor->SetRadius(stats.HiltGap + bladeLength);
  m_sensor->SetChannelMask(stats.TargetMask);
  m_slash->SetSensor(m_sensor.GetHandle());
  m_slash->SetOrbit(m_orbit.GetHandle());
  m_slash->SetVisual(m_sprite.GetHandle());
  m_slash->SetDamage(std::make_unique<DirectDamage>(stats.DamageAmount));
  m_slash->SetCooldown(stats.Cooldown);
  m_slash->SetDuration(stats.SlashDuration);
  m_slash->SetArcLimits(stats.SlashMinArc, stats.SlashMaxArc);
  m_slash->SetMargin(stats.SlashMargin);
  m_trail->SetZOrder(TrailZOrder);
  m_trail->SetColor(stats.TrailColor);
  m_trail->SetTexelSize(stats.TexelSize);
  m_trail->SetRadii(stats.HiltGap + bladeLength * TrailStartRatio,
                    stats.HiltGap + bladeLength);
}

void zorynth::Sword::Attach(Handle<Transform> holder) {
  m_pivot->SetParent(holder, false);
  m_pivot->SetLocal({0.f, 0.f}, sf::Angle::Zero);
}

void zorynth::Sword::Initialize_impl(const GameContext &) {}

void zorynth::Sword::Update_impl(const GameContext &) {}

void zorynth::Sword::CleanUp_impl(const GameContext &) {}
