#include "entities/CloseRangeEnnemy.h"

namespace {
const sf::Vector2f Scale{3.f, 3.f};
// TODO: proto, frame fixe tirée de la spritesheet du wizard
const sf::IntRect SpriteArea{{0, 0}, {32, 32}};
constexpr float MaxSpeed = 150.f;
constexpr float AcceptanceRadius = 40.f;
} // namespace

zorynth::CloseRangeEnnemy::CloseRangeEnnemy(World &world,
                                            const sf::Texture &texture,
                                            sf::Vector2f position)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>(m_transform.GetHandle(),
                                                texture, SpriteArea)),
      m_moveTowardTarget(CreateComponent<MoveTowardTargetComponent>()),
      m_movement(
          CreateComponent<MovementComponent>(m_transform.GetHandle())) {
  m_transform->SetLocal(position, sf::Angle::Zero, Scale);
  m_movement->SetMaxSpeed(MaxSpeed);
  m_moveTowardTarget->SetMovement(m_movement.GetHandle());
  m_moveTowardTarget->SetAcceptanceRadius(AcceptanceRadius);
}

void zorynth::CloseRangeEnnemy::SetTarget(Handle<const Transform> target) {
  m_moveTowardTarget->SetTarget(target);
}

void zorynth::CloseRangeEnnemy::Initialize_impl(const GameContext &) {}

void zorynth::CloseRangeEnnemy::Update_impl(const GameContext &) {}

void zorynth::CloseRangeEnnemy::CleanUp_impl(const GameContext &) {}
