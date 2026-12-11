#ifndef __DEBUG_SKIP_WAVES_COMPONENT
#define __DEBUG_SKIP_WAVES_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class WaveSpawnerComponent;

class DebugSkipWavesComponent : public Component {
public:
  explicit DebugSkipWavesComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<WaveSpawnerComponent> GetSpawner() { return m_spawner; }

private:
  Handle<WaveSpawnerComponent> m_spawner;
};
} // namespace zorynth

#endif // __DEBUG_SKIP_WAVES_COMPONENT
