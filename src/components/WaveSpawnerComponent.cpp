#include "components/WaveSpawnerComponent.h"
#include "components/BleedComponent.h"
#include "components/BurnComponent.h"
#include "components/FrostComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/IWaveListener.h"
#include "core/RandomGenerator.h"
#include "core/World.h"

REGISTER_COMPONENT(WaveSpawnerComponent);

namespace {
zorynth::IWaveListener *AsListener(zorynth::ZObject &object) {
  return dynamic_cast<zorynth::IWaveListener *>(&object);
}

void RemoveStatusEffects(zorynth::Entity &entity) {
  entity.RemoveComponent<zorynth::BurnComponent>();
  entity.RemoveComponent<zorynth::BleedComponent>();
  entity.RemoveComponent<zorynth::FrostComponent>();
}
} // namespace

void zorynth::WaveEntry::Describe(FieldVisitor &visitor) {
  visitor.Field("wave", Wave);
}

zorynth::WaveSpawnerComponent::WaveSpawnerComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::WaveSpawnerComponent::Initialize(const GameContext &context) {
  if (!m_transform.IsValid()) {
    Fatal("WaveSpawnerComponent::Initialize: no transform to spawn around");
  }
  for (int index = 0; index < m_waveCount; index++) {
    if (!m_waves[index].Wave.IsValid() ||
        !m_waves[index].Wave->GetValue().Strategy) {
      Fatal("WaveSpawnerComponent::Initialize: wave without spawn strategy");
    }
  }
  m_world = &GetOwner().Get().GetWorld();
  m_random = &context.Random;
  m_state = State::Idle;
  m_waveIndex = NoWave;
}

void zorynth::WaveSpawnerComponent::Update(const GameContext &context) {
  if (m_isAutoStart && m_state == State::Idle) {
    Start();
  }
  if (m_state == State::Spawning) {
    m_waveElapsed += context.ElapsedTime;
    SpawnDueEntities();
  }
  if (m_state == State::Spawning || m_state == State::Fighting) {
    FinishWaveIfCleared();
  }
}

void zorynth::WaveSpawnerComponent::CleanUp(const GameContext &) {
  m_pool.Clear();
  m_world = nullptr;
}

void zorynth::WaveSpawnerComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("waves", m_waves, m_waveCount);
  visitor.Field("auto_advance", m_isAutoAdvance);
  visitor.Field("auto_start", m_isAutoStart);
  float minRange = m_minRange;
  visitor.Field("min_range", minRange);
  float maxRange = m_maxRange;
  visitor.Field("max_range", maxRange);
  SetSpawnRange(minRange, maxRange);
}

void zorynth::WaveSpawnerComponent::OnEntityReturned(Handle<Entity> entity) {
  RemoveStatusEffects(entity.Get());
  m_pool.Return(entity);
}

void zorynth::WaveSpawnerComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("WaveSpawnerComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

bool zorynth::WaveSpawnerComponent::Start() {
  if (m_state != State::Idle || m_world == nullptr) {
    return false;
  }
  if (m_waveCount == 0) {
    m_state = State::Finished;
    NotifyAllWavesCleared();
    return true;
  }
  StartWave(0);
  return true;
}

bool zorynth::WaveSpawnerComponent::StartNextWave() {
  if (m_state != State::WaitingNextWave) {
    return false;
  }
  StartWave(m_waveIndex + 1);
  return true;
}

const zorynth::EntityWave &
zorynth::WaveSpawnerComponent::GetCurrentWave() const {
  return m_waves[m_waveIndex].Wave->GetValue();
}

void zorynth::WaveSpawnerComponent::SkipToLastWave() {
  if (m_waveCount == 0 || m_waveIndex == m_waveCount - 1) {
    return;
  }
  m_pool.DestroyActive();
  StartWave(m_waveCount - 1);
}

void zorynth::WaveSpawnerComponent::StartWave(int waveIndex) {
  m_waveIndex = waveIndex;
  m_spawnedCount = 0;
  m_waveElapsed = sf::Time::Zero;
  m_state = State::Spawning;
  NotifyWaveStarted();
  SpawnDueEntities();
}

void zorynth::WaveSpawnerComponent::SpawnDueEntities() {
  const EntityWave &wave = GetCurrentWave();
  const int totalCount = wave.CountEntities();
  const int dueCount =
      wave.Strategy->CountDueSpawns(m_waveElapsed, m_spawnedCount, totalCount);
  for (int index = 0; index < dueCount; index++) {
    SpawnEntity(wave);
  }
  if (m_spawnedCount >= totalCount) {
    m_state = State::Fighting;
  }
}

void zorynth::WaveSpawnerComponent::SpawnEntity(const EntityWave &wave) {
  const Handle<Entity> entity = m_pool.Acquire(
      *m_world, wave.FindEntity(m_spawnedCount), HandleOf<ZObject>(*this));
  const Handle<Transform> transform = entity.Get().GetComponent<Transform>();
  if (transform.IsValid()) {
    transform.Get().SetPosition(m_transform.Get().GetPosition() +
                                ComputeSpawnOffset(wave));
  }
  m_spawnedCount++;
  NotifyEntitySpawned(entity);
}

sf::Vector2f zorynth::WaveSpawnerComponent::ComputeSpawnOffset(
    const EntityWave &wave) const {
  const sf::Angle angle =
      wave.Strategy->ComputeSpawnAngle(m_spawnedCount, wave.CountEntities());
  const float distance = m_random->NextFloat(m_minRange, m_maxRange);
  return sf::Vector2f(distance, angle);
}

void zorynth::WaveSpawnerComponent::FinishWaveIfCleared() {
  if (m_state != State::Fighting || m_pool.GetActiveCount() > 0) {
    return;
  }
  NotifyWaveCleared();
  if (m_waveIndex + 1 >= m_waveCount) {
    m_state = State::Finished;
    NotifyAllWavesCleared();
    return;
  }
  m_state = State::WaitingNextWave;
  if (m_isAutoAdvance) {
    StartNextWave();
  }
}

void zorynth::WaveSpawnerComponent::Subscribe(Handle<ZObject> listener) {
  if (!listener.IsValid() || AsListener(listener.Get()) == nullptr) {
    Fatal("WaveSpawnerComponent::Subscribe: listener does not implement "
          "IWaveListener");
  }
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      Fatal("WaveSpawnerComponent::Subscribe: listener already subscribed");
    }
  }
  if (m_listenerCount >= MaxListeners) {
    Fatal("WaveSpawnerComponent::Subscribe: listener capacity exceeded");
  }
  m_listeners[m_listenerCount] = listener;
  m_listenerCount++;
}

void zorynth::WaveSpawnerComponent::Unsubscribe(Handle<ZObject> listener) {
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      for (int next = index + 1; next < m_listenerCount; next++) {
        m_listeners[next - 1] = m_listeners[next];
      }
      m_listenerCount--;
      m_listeners[m_listenerCount].Reset();
      return;
    }
  }
  Fatal("WaveSpawnerComponent::Unsubscribe: listener not subscribed");
}

int zorynth::WaveSpawnerComponent::CopyListeners(
    Handle<ZObject> (&listeners)[MaxListeners]) const {
  for (int index = 0; index < m_listenerCount; index++) {
    listeners[index] = m_listeners[index];
  }
  return m_listenerCount;
}

void zorynth::WaveSpawnerComponent::NotifyWaveStarted() {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = CopyListeners(listeners);
  for (int index = 0; index < listenerCount; index++) {
    if (listeners[index].IsValid()) {
      AsListener(listeners[index].Get())
          ->OnWaveStarted(HandleOf(*this), m_waveIndex);
    }
  }
}

void zorynth::WaveSpawnerComponent::NotifyEntitySpawned(Handle<Entity> entity) {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = CopyListeners(listeners);
  for (int index = 0; index < listenerCount; index++) {
    if (listeners[index].IsValid()) {
      AsListener(listeners[index].Get())
          ->OnEntitySpawned(HandleOf(*this), entity);
    }
  }
}

void zorynth::WaveSpawnerComponent::NotifyWaveCleared() {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = CopyListeners(listeners);
  for (int index = 0; index < listenerCount; index++) {
    if (listeners[index].IsValid()) {
      AsListener(listeners[index].Get())
          ->OnWaveCleared(HandleOf(*this), m_waveIndex);
    }
  }
}

void zorynth::WaveSpawnerComponent::NotifyAllWavesCleared() {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = CopyListeners(listeners);
  for (int index = 0; index < listenerCount; index++) {
    if (listeners[index].IsValid()) {
      AsListener(listeners[index].Get())->OnAllWavesCleared(HandleOf(*this));
    }
  }
}

void zorynth::WaveSpawnerComponent::SetSpawnRange(float minRange,
                                                  float maxRange) {
  if (minRange < 0.f || maxRange < minRange) {
    Fatal("WaveSpawnerComponent::SetSpawnRange: ranges must satisfy 0 <= "
          "min_range <= max_range");
  }
  m_minRange = minRange;
  m_maxRange = maxRange;
}
