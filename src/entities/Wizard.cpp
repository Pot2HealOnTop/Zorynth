#include "entities/Wizard.h"

namespace {
constexpr float TexelSize = 3.f;
constexpr float ColliderRadius = 22.f;
// Le joueur pèse lourd : il écarte les ennemis plus qu'ils ne le poussent.
constexpr float ColliderWeight = 10.f;
constexpr float MaxHealth = 100.f;
} // namespace

zorynth::Wizard::Wizard(World &world,
                        const AssetHandle<AnimationAsset> &walkRight,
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
  m_sprite->SetTexture(walkRight->GetValue().Texture);
  m_sprite->SetTexelSize(TexelSize);
  m_animation->SetSprite(m_sprite.GetHandle());
  m_collider->SetTransform(m_transform.GetHandle());
  m_collider->SetRadius(ColliderRadius);
  m_collider->SetProfile(physics::profile::Player());
  m_collider->SetWeight(ColliderWeight);
  m_movement->SetTransform(m_transform.GetHandle());
  m_movement->SetCollider(m_collider.GetHandle());
  m_playerApplyMove->SetMovement(m_movement.GetHandle());
  m_animation->Play(walkRight->GetValue());
  m_health->SetMaxHealth(MaxHealth);
  m_health->SetHealth(MaxHealth);
}

void zorynth::Wizard::Initialize_impl(const GameContext &) {}

void zorynth::Wizard::Update_impl(const GameContext &) {}

void zorynth::Wizard::CleanUp_impl(const GameContext &) {}
