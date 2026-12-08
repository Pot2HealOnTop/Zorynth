#ifndef __STATS_WATCHER
#define __STATS_WATCHER

#include "core/Handle.h"

namespace zorynth {
class Entity;
class StatsComponent;

class StatsWatcher {
public:
  const StatsComponent *FindChange(Entity &owner);
  void Reset();

private:
  static constexpr int NoRevision = -1;

  Handle<StatsComponent> m_stats;
  int m_revision = NoRevision;
};
} // namespace zorynth

#endif // __STATS_WATCHER
