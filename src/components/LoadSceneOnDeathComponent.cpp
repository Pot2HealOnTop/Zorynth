#include "components/LoadSceneOnDeathComponent.h"
#include "assets/SceneAsset.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/SceneLoader.h"

REGISTER_COMPONENT(LoadSceneOnDeathComponent);

zorynth::LoadSceneOnDeathComponent::LoadSceneOnDeathComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::LoadSceneOnDeathComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("LoadSceneOnDeathComponent::Initialize: no health to listen to");
  }
  if (m_scene.IsNull()) {
    Fatal("LoadSceneOnDeathComponent::Initialize: no scene to load");
  }
  m_scenes = &context.Scenes;
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::LoadSceneOnDeathComponent::Update(const GameContext &) {}

void zorynth::LoadSceneOnDeathComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  m_scenes = nullptr;
}

void zorynth::LoadSceneOnDeathComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  visitor.Field("scene", m_scene);
}

void zorynth::LoadSceneOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  if (m_scenes == nullptr) {
    Fatal("LoadSceneOnDeathComponent::OnDeath: the component is not "
          "initialized");
  }
  m_scenes->RequestLoad(m_scene.GetKey());
}

void zorynth::LoadSceneOnDeathComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("LoadSceneOnDeathComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}
