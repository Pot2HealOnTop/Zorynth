#include "components/ThrustAttackComponent.h"
#include "components/HealthComponent.h"
#include "components/OrbitComponent.h"
#include "components/ParticleBurstComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "core/TimeScaler.h"
#include "core/World.h"

REGISTER_COMPONENT(ThrustAttackComponent);

namespace {
constexpr float FrozenTimeScale = 0.f;

sf::Vector2f NormalizedOr(sf::Vector2f vector, sf::Vector2f fallback) {
  return vector == sf::Vector2f{} ? fallback : vector.normalized();
}

sf::Vector2f PushDirection(sf::Vector2f away, sf::Vector2f dashDirection) {
  const float backward = away.dot(dashDirection);
  if (backward < 0.f) {
    away -= dashDirection * backward;
  }
  return NormalizedOr(away, dashDirection);
}

void CheckPositive(float value, const char *message) {
  if (value <= 0.f) {
    zorynth::Fatal(message);
  }
}
} // namespace

zorynth::ThrustAttackComponent::ThrustAttackComponent(Handle<Entity> owner)
    : AttackComponent(owner) {}

void zorynth::ThrustAttackComponent::Initialize(const GameContext &context) {
  if (!m_transform.IsValid() || !m_sensor.IsValid()) {
    Fatal("ThrustAttackComponent::Initialize: needs a transform and a sensor");
  }
  m_time = &context.Time;
  m_physics = &context.Physics;
  m_cooldownElapsed = sf::Time::Zero;
  m_charges = m_maxCharges;
  SetVisualVisible(false);
}

void zorynth::ThrustAttackComponent::Update(const GameContext &context) {
  Recharge(context.ElapsedTime);
  if (m_isThrusting) {
    m_thrustElapsed += m_time->GetRealElapsed();
    const float progress =
        m_thrustElapsed < m_duration ? m_thrustElapsed / m_duration : 1.f;
    GetWielder().SetPosition(m_from + m_direction * m_distance * progress);
    if (progress >= 1.f) {
      Finish();
    }
    return;
  }
  if (IsAutoTrigger()) {
    Trigger();
  }
}

void zorynth::ThrustAttackComponent::CleanUp(const GameContext &) {
  if (m_isThrusting) {
    ReleaseOrbit();
  }
  m_isThrusting = false;
  m_time = nullptr;
  m_physics = nullptr;
}

void zorynth::ThrustAttackComponent::Describe(FieldVisitor &visitor) {
  AttackComponent::Describe(visitor);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<OrbitComponent> orbit = m_orbit;
  visitor.Field("orbit", orbit);
  SetOrbit(orbit);
  visitor.Field("damage", m_damage);
  visitor.Field("trail", m_trail);
  sf::Time cooldown = m_cooldown;
  visitor.Field("cooldown", cooldown);
  SetCooldown(cooldown);
  int maxCharges = m_maxCharges;
  visitor.Field("charges", maxCharges);
  SetMaxCharges(maxCharges);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  float distance = m_distance;
  visitor.Field("distance", distance);
  SetDistance(distance);
  float width = m_width;
  visitor.Field("width", width);
  SetWidth(width);
  float pushRadius = m_pushRadius;
  visitor.Field("push_radius", pushRadius);
  SetPushRadius(pushRadius);
  float trailSpacing = m_trailSpacing;
  visitor.Field("trail_spacing", trailSpacing);
  SetTrailSpacing(trailSpacing);
}

bool zorynth::ThrustAttackComponent::Trigger() {
  if (m_isThrusting || m_charges <= 0 || m_time == nullptr) {
    return false;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const int nearest = sensor.FindNearest();
  if (nearest < 0) {
    return false;
  }
  m_from = GetWielder().GetPosition();
  m_direction =
      NormalizedOr(sensor.GetTargetPosition(nearest) - m_from, m_direction);
  m_isThrusting = true;
  SetVisualVisible(true);
  m_thrustElapsed = sf::Time::Zero;
  m_charges--;
  m_time->RequestSlowMotion(FrozenTimeScale, m_duration);
  ProtectWielder();
  PointOrbitAlongThrust();
  return true;
}

void zorynth::ThrustAttackComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ThrustAttackComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::ThrustAttackComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("ThrustAttackComponent::SetSensor: sensor owned by another entity");
  }
  m_sensor = sensor;
}

void zorynth::ThrustAttackComponent::SetOrbit(Handle<OrbitComponent> orbit) {
  if (orbit.IsValid() && orbit.Get().GetOwner() != GetOwner()) {
    Fatal("ThrustAttackComponent::SetOrbit: orbit owned by another entity");
  }
  m_orbit = orbit;
}

void zorynth::ThrustAttackComponent::SetCooldown(sf::Time cooldown) {
  if (cooldown < sf::Time::Zero) {
    Fatal("ThrustAttackComponent::SetCooldown: negative cooldown");
  }
  m_cooldown = cooldown;
}

void zorynth::ThrustAttackComponent::SetMaxCharges(int maxCharges) {
  if (maxCharges <= 0) {
    Fatal("ThrustAttackComponent::SetMaxCharges: charges must be positive");
  }
  m_maxCharges = maxCharges;
  m_charges = maxCharges;
}

void zorynth::ThrustAttackComponent::SetDuration(sf::Time duration) {
  CheckPositive(duration.asSeconds(),
                "ThrustAttackComponent::SetDuration: duration must be "
                "positive");
  m_duration = duration;
}

void zorynth::ThrustAttackComponent::SetDistance(float distance) {
  CheckPositive(distance, "ThrustAttackComponent::SetDistance: distance must "
                          "be positive");
  m_distance = distance;
}

void zorynth::ThrustAttackComponent::SetWidth(float width) {
  CheckPositive(width,
                "ThrustAttackComponent::SetWidth: width must be positive");
  m_width = width;
}

void zorynth::ThrustAttackComponent::SetPushRadius(float pushRadius) {
  if (pushRadius < 0.f) {
    Fatal("ThrustAttackComponent::SetPushRadius: negative push radius");
  }
  m_pushRadius = pushRadius;
}

void zorynth::ThrustAttackComponent::SetTrailSpacing(float trailSpacing) {
  CheckPositive(trailSpacing, "ThrustAttackComponent::SetTrailSpacing: "
                              "spacing must be positive");
  m_trailSpacing = trailSpacing;
}

zorynth::Transform &zorynth::ThrustAttackComponent::GetWielder() {
  const Handle<Transform> parent = m_transform.Get().GetParent();
  return parent.IsValid() ? parent.Get() : m_transform.Get();
}

void zorynth::ThrustAttackComponent::ProtectWielder() {
  const Handle<HealthComponent> health =
      GetWielder().GetOwner().Get().GetComponent<HealthComponent>();
  if (health.IsValid()) {
    health.Get().GrantInvincibility(m_duration);
  }
}

void zorynth::ThrustAttackComponent::PointOrbitAlongThrust() {
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetPaused(true);
    m_orbit.Get().SetAngle(m_direction.angle());
  }
}

void zorynth::ThrustAttackComponent::ReleaseOrbit() {
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetPaused(false);
  }
}

void zorynth::ThrustAttackComponent::Recharge(sf::Time elapsed) {
  if (m_charges >= m_maxCharges) {
    m_cooldownElapsed = sf::Time::Zero;
    return;
  }
  m_cooldownElapsed += elapsed;
  if (m_cooldownElapsed >= m_cooldown) {
    m_cooldownElapsed -= m_cooldown;
    m_charges++;
  }
}

void zorynth::ThrustAttackComponent::Finish() {
  m_isThrusting = false;
  ReleaseOrbit();
  SetVisualVisible(false);
  HitTargets();
  SpawnTrail();
}

int zorynth::ThrustAttackComponent::CollectHits(
    OverlapResult (&hits)[MaxHits]) {
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_sensor.Get().GetChannelMask();
  const sf::Vector2f to = m_from + m_direction * m_distance;
  int count =
      m_physics->OverlapBox((m_from + to) / 2.f, {m_distance / 2.f, m_width},
                            m_direction.angle(), filter, hits, MaxHits);
  OverlapResult around[MaxHits]{};
  const int aroundCount =
      m_physics->OverlapCircle(to, m_pushRadius, filter, around, MaxHits);
  for (int index = 0; index < aroundCount && count < MaxHits; index++) {
    bool isKnown = false;
    for (int known = 0; known < count; known++) {
      isKnown = isKnown || hits[known].OwnerEntity == around[index].OwnerEntity;
    }
    if (!isKnown) {
      hits[count] = around[index];
      count++;
    }
  }
  return count;
}

void zorynth::ThrustAttackComponent::HitTargets() {
  SetLastHitCount(0);
  if (!m_damage || m_physics == nullptr) {
    return;
  }
  OverlapResult hits[MaxHits]{};
  const int count = CollectHits(hits);
  const sf::Vector2f to = m_from + m_direction * m_distance;
  int damagedCount = 0;
  for (int index = 0; index < count; index++) {
    const Handle<Entity> entity = hits[index].OwnerEntity;
    if (!entity.IsValid()) {
      continue;
    }
    const Handle<Transform> target = entity.Get().GetComponent<Transform>();
    const sf::Vector2f away =
        target.IsValid() ? target.Get().GetPosition() - to : sf::Vector2f{};
    if (m_damage->Apply(entity.Get().GetComponent<HealthComponent>(),
                        PushDirection(away, m_direction))) {
      damagedCount++;
    }
  }
  SetLastHitCount(damagedCount);
}

void zorynth::ThrustAttackComponent::SpawnTrail() {
  if (!m_trail.IsValid()) {
    return;
  }
  World &world = GetOwner().Get().GetWorld();
  const int trailCount = static_cast<int>(m_distance / m_trailSpacing) + 1;
  for (int index = 0; index < trailCount; index++) {
    const float offset = static_cast<float>(index) * m_trailSpacing;
    const Handle<Entity> spawned = world.Spawn(m_trail);
    const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
    const Handle<ParticleBurstComponent> burst =
        spawned.Get().GetComponent<ParticleBurstComponent>();
    if (!transform.IsValid() || !burst.IsValid()) {
      Fatal("ThrustAttackComponent::SpawnTrail: the trail entity needs a "
            "transform and a particle burst");
    }
    transform.Get().SetPosition(m_from + m_direction * offset);
    burst.Get().Emit(-m_direction);
  }
}
