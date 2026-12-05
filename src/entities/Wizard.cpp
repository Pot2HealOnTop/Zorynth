#include "entities/Wizard.h"

namespace {
const sf::Vector2i FrameSize{32, 32};
constexpr float TexelSize = 3.f;
constexpr float ColliderRadius = 22.f;
// Le joueur pèse lourd : il écarte les ennemis plus qu'ils ne le poussent.
constexpr float ColliderWeight = 10.f;
constexpr float MaxHealth = 100.f;

zorynth::Animation
MakeWalkRight(const zorynth::AssetHandle<zorynth::TextureAsset> &texture) {
  zorynth::Animation animation{};
  animation.Texture = texture;
  animation.FrameSize = FrameSize;
  animation.FirstCell = {0, 2};
  animation.FrameCount = 4;
  animation.FrameDuration = sf::milliseconds(150);
  animation.Mode = zorynth::AnimationMode::Loop;
  return animation;
}
} // namespace

zorynth::Wizard::Wizard(World &world,
                        const AssetHandle<TextureAsset> &texture,
                        sf::Vector2f position)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()),
      m_animation(CreateComponent<AnimationComponent>()),
      m_playerApplyMove(CreateComponent<PlayerApplyMoveComponent>()),
      m_movement(CreateComponent<MovementComponent>()),
      m_collider(CreateComponent<CircleColliderComponent>()),
      m_health(CreateComponent<HealthComponent>()) {
  m_transform->SetLocal(position, sf::Angle::Zero);
  m_sprite->SetTransform(m_transform.GetHandle());
  m_sprite->SetTexture(texture);
  m_sprite->SetTexelSize(TexelSize);
  m_animation->SetSprite(m_sprite.GetHandle());
  m_collider->SetTransform(m_transform.GetHandle());
  m_collider->SetRadius(ColliderRadius);
  m_collider->SetProfile(physics::profile::Player());
  m_collider->SetWeight(ColliderWeight);
  m_movement->SetTransform(m_transform.GetHandle());
  m_movement->SetCollider(m_collider.GetHandle());
  m_playerApplyMove->SetMovement(m_movement.GetHandle());
  m_animation->Play(MakeWalkRight(texture));
  m_health->SetMaxHealth(MaxHealth);
  m_health->SetHealth(MaxHealth);
}

void zorynth::Wizard::Initialize_impl(const GameContext &) {}

void zorynth::Wizard::Update_impl(const GameContext &) {}

void zorynth::Wizard::CleanUp_impl(const GameContext &) {}
