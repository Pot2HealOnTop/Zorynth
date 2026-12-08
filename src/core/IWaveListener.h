#ifndef __IWAVE_LISTENER
#define __IWAVE_LISTENER

#include "core/Handle.h"

namespace zorynth {
class Entity;
class WaveSpawnerComponent;

class IWaveListener {
public:
  virtual ~IWaveListener() = default;

  virtual void OnWaveStarted(Handle<WaveSpawnerComponent>, int) {}
  virtual void OnEntitySpawned(Handle<WaveSpawnerComponent>, Handle<Entity>) {}
  virtual void OnWaveCleared(Handle<WaveSpawnerComponent>, int) {}
  virtual void OnAllWavesCleared(Handle<WaveSpawnerComponent>) {}
};
} // namespace zorynth

#endif // __IWAVE_LISTENER
