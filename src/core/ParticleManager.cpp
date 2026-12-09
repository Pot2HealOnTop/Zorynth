#include "core/ParticleManager.h"
#include "components/ParticleBatchComponent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/World.h"

void zorynth::ParticleManager::Emit(
    const AssetHandle<ParticleEffectAsset> &effect, sf::Vector2f position,
    sf::Vector2f direction) {
  if (!effect.IsValid()) {
    Fatal("ParticleManager::Emit: invalid effect");
  }
  FindOrCreateBatch(effect).Emit(position, direction);
}

zorynth::ParticleBatchComponent &zorynth::ParticleManager::FindOrCreateBatch(
    const AssetHandle<ParticleEffectAsset> &effect) {
  int freeSlot = MaxEffects;
  for (int index = 0; index < MaxEffects; index++) {
    if (!m_batches[index].IsValid()) {
      freeSlot = freeSlot == MaxEffects ? index : freeSlot;
      continue;
    }
    if (m_batches[index].Get().GetEffect() == effect) {
      return m_batches[index].Get();
    }
  }
  if (freeSlot == MaxEffects) {
    Fatal("ParticleManager::FindOrCreateBatch: too many particle effects");
  }
  const Handle<ParticleBatchComponent> batch =
      m_world.Spawn().Get().AddComponent<ParticleBatchComponent>();
  batch.Get().SetEffect(effect);
  m_batches[freeSlot] = batch;
  return batch.Get();
}
