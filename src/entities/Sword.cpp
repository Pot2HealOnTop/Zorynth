#include "entities/Sword.h"
#include "abilities/DirectDamage.h"
#include <utility>

namespace {
constexpr int BladeZOrder = 2;
constexpr int TrailZOrder = 1;
constexpr float TrailStartRatio = 0.4f;
const sf::Angle BladeFacing = sf::degrees(90.f);
} // namespace

zorynth::Sword::Sword(World &world, AssetHandle<TextureAsset> texture,
                      const SwordStats &stats)
    : Entity(world), m_texture(std::move(texture)),
      m_pivot(CreateComponent<Transform>()),
      m_blade(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>(
          m_blade.GetHandle(), m_texture->GetTexture(), stats.Area)),
      m_orbit(CreateComponent<OrbitComponent>(m_blade.GetHandle())),
      m_sensor(CreateComponent<TargetSensorComponent>(m_pivot.GetHandle())),
      m_slash(CreateComponent<SlashComponent>(
          m_sensor.GetHandle(), m_orbit.GetHandle(), m_sprite.GetHandle(),
          std::make_unique<DirectDamage>(stats.DamageAmount))),
      m_trail(CreateComponent<SlashTrailComponent>(m_pivot.GetHandle(),
                                                   m_slash.GetHandle())) {
  const float bladeLength =
      static_cast<float>(stats.Area.size.y) * stats.TexelSize;
  m_blade->SetParent(m_pivot.GetHandle(), false);
  m_sprite->SetTexelSize(stats.TexelSize);
  m_sprite->SetZOrder(BladeZOrder);
  m_orbit->SetRadius(stats.HiltGap + bladeLength / 2.f);
  m_orbit->SetFacingOffset(BladeFacing);
  m_orbit->SetAngularSpeed(stats.OrbitSpeed);
  m_sensor->SetRadius(stats.HiltGap + bladeLength);
  m_sensor->SetChannelMask(stats.TargetMask);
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

void zorynth::Sword::CleanUp_impl(const GameContext &) { m_texture.Reset(); }
