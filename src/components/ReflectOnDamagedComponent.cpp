#include "components/ReflectOnDamagedComponent.h"
#include "abilities/Damage.h"
#include "components/ColliderComponent.h"
#include "components/HealthComponent.h"
#include "components/ParticleEmitterComponent.h"
#include "components/ProjectileComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(ReflectOnDamagedComponent);

zorynth::ReflectOnDamagedComponent::ReflectOnDamagedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ReflectOnDamagedComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid() || !m_projectile.IsValid() || !m_collider.IsValid()) {
    Fatal("ReflectOnDamagedComponent::Initialize: needs a health, a "
          "projectile and a collider");
  }
  ProjectileComponent &projectile = m_projectile.Get();
  m_originalTargetChannels = projectile.GetTargetChannels();
  m_originalChannel = m_collider.Get().GetProfile().Channel;
  m_originalDamage = projectile.GetDamage() != nullptr
                         ? projectile.GetDamage()->GetAmount()
                         : 0.f;
  if (m_emitter.IsValid()) {
    m_originalEffect = m_emitter.Get().GetEffect();
  }
  m_isReflected = false;
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::ReflectOnDamagedComponent::Update(const GameContext &) {}

void zorynth::ReflectOnDamagedComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  Restore();
}

void zorynth::ReflectOnDamagedComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<ProjectileComponent> projectile = m_projectile;
  visitor.Field("projectile", projectile);
  SetProjectile(projectile);
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  Handle<ParticleEmitterComponent> emitter = m_emitter;
  visitor.Field("emitter", emitter);
  SetEmitter(emitter);
  visitor.Field("reflected_target_channels", m_reflectedTargetChannels,
                physics::CollisionChannelNames);
  visitor.Field("reflected_channel", m_reflectedChannel,
                physics::CollisionChannelNames);
  float reflectedDamage = m_reflectedDamage;
  visitor.Field("reflected_damage", reflectedDamage);
  SetReflectedDamage(reflectedDamage);
  visitor.Field("reflected_effect", m_reflectedEffect);
}

void zorynth::ReflectOnDamagedComponent::OnDamaged(Handle<HealthComponent>,
                                                   const DamageEvent &) {
  if (!m_isReflected) {
    Reflect();
  }
}

void zorynth::ReflectOnDamagedComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("ReflectOnDamagedComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::ReflectOnDamagedComponent::SetProjectile(
    Handle<ProjectileComponent> projectile) {
  if (projectile.IsValid() && projectile.Get().GetOwner() != GetOwner()) {
    Fatal("ReflectOnDamagedComponent::SetProjectile: projectile owned by "
          "another entity");
  }
  m_projectile = projectile;
}

void zorynth::ReflectOnDamagedComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("ReflectOnDamagedComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::ReflectOnDamagedComponent::SetEmitter(
    Handle<ParticleEmitterComponent> emitter) {
  if (emitter.IsValid() && emitter.Get().GetOwner() != GetOwner()) {
    Fatal("ReflectOnDamagedComponent::SetEmitter: emitter owned by another "
          "entity");
  }
  m_emitter = emitter;
}

void zorynth::ReflectOnDamagedComponent::SetReflectedDamage(
    float reflectedDamage) {
  if (reflectedDamage < 0.f) {
    Fatal("ReflectOnDamagedComponent::SetReflectedDamage: negative damage");
  }
  m_reflectedDamage = reflectedDamage;
}

void zorynth::ReflectOnDamagedComponent::Reflect() {
  if (!m_projectile.IsValid() || !m_collider.IsValid()) {
    return;
  }
  m_isReflected = true;
  ProjectileComponent &projectile = m_projectile.Get();
  projectile.SetTargetChannels(m_reflectedTargetChannels);
  if (projectile.GetDamage() != nullptr) {
    projectile.GetDamage()->SetAmount(m_reflectedDamage);
  }
  projectile.Redirect((-projectile.GetDirection()).angle());
  m_collider.Get().SetChannel(m_reflectedChannel);
  if (m_emitter.IsValid() && m_reflectedEffect.IsValid()) {
    m_emitter.Get().SetEffect(m_reflectedEffect);
  }
}

void zorynth::ReflectOnDamagedComponent::Restore() {
  if (!m_isReflected) {
    return;
  }
  m_isReflected = false;
  if (m_projectile.IsValid()) {
    ProjectileComponent &projectile = m_projectile.Get();
    projectile.SetTargetChannels(m_originalTargetChannels);
    if (projectile.GetDamage() != nullptr) {
      projectile.GetDamage()->SetAmount(m_originalDamage);
    }
  }
  if (m_collider.IsValid()) {
    m_collider.Get().SetChannel(m_originalChannel);
  }
  if (m_emitter.IsValid()) {
    m_emitter.Get().SetEffect(m_originalEffect);
  }
}
