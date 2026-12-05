#include "entities/Knight.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "generated/AssetCatalog.h"
#include "physics/CollisionChannel.h"

namespace {
const sf::IntRect FrontIdleCell{{0, 0}, {16, 32}};
constexpr float TexelSize = 3.f;
constexpr float ColliderRadius = 22.f;
constexpr float ColliderWeight = 10.f;
constexpr float MaxHealth = 100.f;
const sf::Vector2i SwordSlotSize{16, 32};
constexpr int BaseSwordSlot = 1;

zorynth::SwordStats BaseSword() {
  zorynth::SwordStats stats{};
  stats.Area = {{SwordSlotSize.x * BaseSwordSlot, 0}, SwordSlotSize};
  stats.TexelSize = TexelSize;
  stats.HiltGap = 8.f;
  stats.DamageAmount = 20.f;
  stats.Cooldown = sf::seconds(0.8f);
  stats.SlashDuration = sf::seconds(0.1f);
  stats.SlashMinArc = sf::degrees(90.f);
  stats.SlashMaxArc = sf::degrees(180.f);
  stats.SlashMargin = sf::degrees(20.f);
  stats.OrbitSpeed = sf::degrees(180.f);
  stats.TrailColor = sf::Color(200, 225, 255);
  stats.TargetMask =
      zorynth::physics::ToMask(zorynth::physics::CollisionChannel::Enemy);
  return stats;
}
} // namespace

zorynth::Knight::Knight(World &world, AssetManager &assets,
                        const AssetHandle<TextureAsset> &texture,
                        const AssetHandle<TextureAsset> &palette,
                        const AssetHandle<ShaderAsset> &paletteShader,
                        const AssetHandle<TextureAsset> &swordTexture,
                        sf::Vector2f position)
    : Entity(world), m_swordTexture(swordTexture),
      m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()),
      m_animation(CreateComponent<AnimationComponent>()),
      m_playerApplyMove(CreateComponent<PlayerApplyMoveComponent>()),
      m_movement(CreateComponent<MovementComponent>()),
      m_animator(CreateComponent<KnightAnimatorComponent>()),
      m_collider(CreateComponent<CircleColliderComponent>()),
      m_health(CreateComponent<HealthComponent>()),
      m_debugPaletteSwap(CreateComponent<DebugPaletteSwapComponent>()) {
  m_transform->SetLocal(position, sf::Angle::Zero);
  m_sprite->SetTransform(m_transform.GetHandle());
  m_sprite->SetTexture(texture, FrontIdleCell);
  m_sprite->SetTexelSize(TexelSize);
  m_animation->SetSprite(m_sprite.GetHandle());
  m_sprite->SetPalette(paletteShader, palette);
  m_debugPaletteSwap->SetSprite(m_sprite.GetHandle());
  m_collider->SetTransform(m_transform.GetHandle());
  m_collider->SetRadius(ColliderRadius);
  m_collider->SetProfile(physics::profile::Player());
  m_collider->SetWeight(ColliderWeight);
  m_movement->SetTransform(m_transform.GetHandle());
  m_movement->SetCollider(m_collider.GetHandle());
  m_playerApplyMove->SetMovement(m_movement.GetHandle());
  SetAnimations(assets);
  m_animator->SetMovement(m_movement.GetHandle());
  m_animator->SetAnimation(m_animation.GetHandle());
  m_health->SetMaxHealth(MaxHealth);
  m_health->SetHealth(MaxHealth);
}

void zorynth::Knight::SetAnimations(AssetManager &assets) {
  using Facing = KnightAnimatorComponent::Facing;
  KnightAnimatorComponent &animator = *m_animator;
  animator.SetIdleAnimation(
      Facing::Front,
      assets.Load(catalog::AnimationsKnightIdleFrontAnimation.GetKey()));
  animator.SetIdleAnimation(
      Facing::Back,
      assets.Load(catalog::AnimationsKnightIdleBackAnimation.GetKey()));
  animator.SetIdleAnimation(
      Facing::Right,
      assets.Load(catalog::AnimationsKnightIdleRightAnimation.GetKey()));
  animator.SetIdleAnimation(
      Facing::Left,
      assets.Load(catalog::AnimationsKnightIdleLeftAnimation.GetKey()));
  animator.SetWalkAnimation(
      Facing::Front,
      assets.Load(catalog::AnimationsKnightWalkFrontAnimation.GetKey()));
  animator.SetWalkAnimation(
      Facing::Back,
      assets.Load(catalog::AnimationsKnightWalkBackAnimation.GetKey()));
  animator.SetWalkAnimation(
      Facing::Right,
      assets.Load(catalog::AnimationsKnightWalkRightAnimation.GetKey()));
  animator.SetWalkAnimation(
      Facing::Left,
      assets.Load(catalog::AnimationsKnightWalkLeftAnimation.GetKey()));
}

void zorynth::Knight::Initialize_impl(const GameContext &) {
  m_sword = GetWorld().Spawn<Sword>(m_swordTexture, BaseSword());
  m_sword.Get().Attach(m_transform.GetHandle());
}

void zorynth::Knight::Update_impl(const GameContext &) {}

void zorynth::Knight::CleanUp_impl(const GameContext &) {
  if (m_sword.IsValid()) {
    m_sword.Get().Destroy();
  }
  m_sword.Reset();
  m_swordTexture.Reset();
}
