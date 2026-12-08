#include "components/StatsWatcher.h"
#include "components/StatsComponent.h"

const zorynth::StatsComponent *
zorynth::StatsWatcher::FindChange(Entity &owner) {
  if (!m_stats.IsValid()) {
    m_stats = StatsComponent::FindAbove(owner);
    m_revision = NoRevision;
  }
  if (!m_stats.IsValid() || m_stats.Get().GetRevision() == m_revision) {
    return nullptr;
  }
  m_revision = m_stats.Get().GetRevision();
  return &m_stats.Get();
}

void zorynth::StatsWatcher::Reset() {
  m_stats.Reset();
  m_revision = NoRevision;
}
