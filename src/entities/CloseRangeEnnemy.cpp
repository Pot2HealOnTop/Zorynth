#include "entities/CloseRangeEnnemy.h"
#include "abilities/DirectDamage.h"

namespace {
constexpr float TexelSize = 3.f;
// TODO: proto, frame fixe tirée de la spritesheet du wizard
const sf::IntRect SpriteArea{{0, 0}, {32, 32}};
constexpr float MaxSpeed = 150.f;
constexpr float ColliderRadius = 22.f;
constexpr float ColliderWeight = 1.f;
constexpr float AcceptanceRadius = 40.f;
constexpr float ContactDamageAmount = 10.f;
constexpr float MaxHealth = 50.f;
} // namespace

zorynth::CloseRangeEnnemy::CloseRangeEnnemy(
    World &world, const AssetHandle<TextureAsset> &texture,
    sf::Vector2f position)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()),
      m_moveTowardTarget(CreateComponent<MoveTowardTargetComponent>()),
      m_movement(CreateComponent<MovementComponent>()),
      m_collider(CreateComponent<CircleColliderComponent>()),
      m_contactDamage(CreateComponent<ContactDamageComponent>()),
      m_health(CreateComponent<HealthComponent>()) {
  m_transform->SetLocal(position, sf::Angle::Zero);
  m_sprite->SetTransform(m_transform.GetHandle());
  m_sprite->SetTexture(texture, SpriteArea);
  m_sprite->SetTexelSize(TexelSize);
  m_collider->SetTransform(m_transform.GetHandle());
  m_collider->SetRadius(ColliderRadius);
  m_collider->SetProfile(physics::profile::Enemy());
  m_collider->SetWeight(ColliderWeight);
  m_contactDamage->SetCollider(m_collider.GetHandle());
  m_contactDamage->SetTargetChannel(physics::CollisionChannel::Player);
  m_contactDamage->SetDamage(
      std::make_unique<DirectDamage>(ContactDamageAmount));
  m_movement->SetTransform(m_transform.GetHandle());
  m_movement->SetCollider(m_collider.GetHandle());
  m_movement->SetMaxSpeed(MaxSpeed);
  m_moveTowardTarget->SetMovement(m_movement.GetHandle());
  m_moveTowardTarget->SetAcceptanceRadius(AcceptanceRadius);
  m_health->SetMaxHealth(MaxHealth);
  m_health->SetHealth(MaxHealth);
}

void zorynth::CloseRangeEnnemy::SetTarget(Handle<const Transform> target) {
  m_moveTowardTarget->SetTarget(target);
}

void zorynth::CloseRangeEnnemy::Initialize_impl(const GameContext &) {}

void zorynth::CloseRangeEnnemy::Update_impl(const GameContext &) {}

void zorynth::CloseRangeEnnemy::CleanUp_impl(const GameContext &) {}
