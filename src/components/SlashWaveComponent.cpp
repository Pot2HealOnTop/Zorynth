#include "components/SlashWaveComponent.h"
#include "components/HealthComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "core/PhysicsQuery.h"
#include "physics/CollisionChannel.h"

REGISTER_COMPONENT(SlashWaveComponent);

namespace {
void CheckPositive(float value, const char *message) {
  if (value <= 0.f) {
    zorynth::Fatal(message);
  }
}
} // namespace

zorynth::SlashWaveComponent::SlashWaveComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SlashWaveComponent::Initialize(const GameContext &context) {
  if (!m_transform.IsValid() || !m_damage) {
    Fatal("SlashWaveComponent::Initialize: needs a transform and a damage");
  }
  m_physics = &context.Physics;
}

void zorynth::SlashWaveComponent::Update(const GameContext &context) {
  const float step = m_speed * context.ElapsedTime.asSeconds();
  Transform &transform = m_transform.Get();
  transform.SetPosition(transform.GetPosition() + m_direction * step);
  m_travelled += step;
  HitOverlappingTargets();
  if (m_travelled >= m_distance) {
    GetOwner().Get().Destroy();
  }
}

void zorynth::SlashWaveComponent::CleanUp(const GameContext &) {
  m_physics = nullptr;
  m_travelled = 0.f;
  m_hitCount = 0;
}

void zorynth::SlashWaveComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("damage", m_damage);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
  float speed = m_speed;
  visitor.Field("speed", speed);
  SetSpeed(speed);
  float distance = m_distance;
  visitor.Field("distance", distance);
  SetDistance(distance);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
}

void zorynth::SlashWaveComponent::Launch(sf::Vector2f from,
                                         sf::Angle direction) {
  m_direction = sf::Vector2f{1.f, direction};
  m_travelled = 0.f;
  m_hitCount = 0;
  m_transform.Get().SetPosition(from);
  m_transform.Get().SetRotation(direction);
}

void zorynth::SlashWaveComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("SlashWaveComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::SlashWaveComponent::SetSpeed(float speed) {
  CheckPositive(speed, "SlashWaveComponent::SetSpeed: speed must be positive");
  m_speed = speed;
}

void zorynth::SlashWaveComponent::SetDistance(float distance) {
  CheckPositive(distance,
                "SlashWaveComponent::SetDistance: distance must be positive");
  m_distance = distance;
}

void zorynth::SlashWaveComponent::SetRadius(float radius) {
  CheckPositive(radius,
                "SlashWaveComponent::SetRadius: radius must be positive");
  m_radius = radius;
}

void zorynth::SlashWaveComponent::HitOverlappingTargets() {
  if (m_physics == nullptr) {
    return;
  }
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_channelMask;
  OverlapResult hits[MaxHits]{};
  const int count = m_physics->OverlapCircle(m_transform.Get().GetPosition(),
                                             m_radius, filter, hits, MaxHits);
  for (int index = 0; index < count; index++) {
    const Handle<Entity> entity = hits[index].OwnerEntity;
    if (!entity.IsValid() || HasHit(entity) || m_hitCount >= MaxHits) {
      continue;
    }
    RememberHit(entity);
    m_damage->Apply(entity.Get().GetComponent<HealthComponent>(), m_direction);
  }
}

bool zorynth::SlashWaveComponent::HasHit(Handle<Entity> entity) const {
  for (int index = 0; index < m_hitCount; index++) {
    if (m_hits[index] == entity) {
      return true;
    }
  }
  return false;
}

void zorynth::SlashWaveComponent::RememberHit(Handle<Entity> entity) {
  m_hits[m_hitCount] = entity;
  m_hitCount++;
}
