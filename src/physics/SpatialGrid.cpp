#include "physics/SpatialGrid.h"
#include "physics/PhysicsError.h"
#include <cmath>

namespace {
constexpr int EmptyBucket = -1;
constexpr std::uint32_t HashPrimeX = 73856093u;
constexpr std::uint32_t HashPrimeY = 19349663u;
} // namespace

zorynth::physics::SpatialGrid::SpatialGrid() { Clear(); }

void zorynth::physics::SpatialGrid::SetCellSize(float cellSize) {
  if (cellSize <= 0.f) {
    ReportError("SpatialGrid::SetCellSize: cell size must be positive");
  }
  m_cellSize = cellSize;
  Clear();
}

void zorynth::physics::SpatialGrid::Clear() {
  for (std::size_t index = 0; index < BucketCount; index++) {
    m_bucketHeads[index] = EmptyBucket;
  }
  m_entryCount = 0;
}

void zorynth::physics::SpatialGrid::Insert(std::uint32_t item,
                                           const Aabb &bounds) {
  if (item >= MaxItems) {
    ReportError("SpatialGrid::Insert: item index out of range");
  }
  const CellCoord minCell = ToCell(bounds.Min);
  const CellCoord maxCell = ToCell(bounds.Max);
  for (int cellY = minCell.Y; cellY <= maxCell.Y; cellY++) {
    for (int cellX = minCell.X; cellX <= maxCell.X; cellX++) {
      if (m_entryCount >= static_cast<int>(MaxEntries)) {
        ReportError("SpatialGrid::Insert: entry capacity exceeded");
      }
      const std::uint32_t bucket = HashCell(cellX, cellY);
      Entry &entry = m_entries[m_entryCount];
      entry.CellX = cellX;
      entry.CellY = cellY;
      entry.Item = item;
      entry.Next = m_bucketHeads[bucket];
      m_bucketHeads[bucket] = m_entryCount;
      m_entryCount++;
    }
  }
}

int zorynth::physics::SpatialGrid::Query(const Aabb &bounds,
                                         std::uint32_t *outItems,
                                         int capacity) {
  m_queryStamp++;
  // Le compteur a fait le tour : on repart de zéro pour ne pas confondre
  // une ancienne requête avec la requête courante.
  if (m_queryStamp == 0) {
    for (std::size_t index = 0; index < MaxItems; index++) {
      m_itemQueryStamps[index] = 0;
    }
    m_queryStamp = 1;
  }

  int count = 0;
  const CellCoord minCell = ToCell(bounds.Min);
  const CellCoord maxCell = ToCell(bounds.Max);
  for (int cellY = minCell.Y; cellY <= maxCell.Y; cellY++) {
    for (int cellX = minCell.X; cellX <= maxCell.X; cellX++) {
      int entryIndex = m_bucketHeads[HashCell(cellX, cellY)];
      while (entryIndex != EmptyBucket) {
        const Entry &entry = m_entries[entryIndex];
        entryIndex = entry.Next;
        if (entry.CellX != cellX || entry.CellY != cellY ||
            m_itemQueryStamps[entry.Item] == m_queryStamp) {
          continue;
        }
        if (count >= capacity) {
          ReportError("SpatialGrid::Query: output capacity exceeded");
        }
        m_itemQueryStamps[entry.Item] = m_queryStamp;
        outItems[count] = entry.Item;
        count++;
      }
    }
  }
  return count;
}

zorynth::physics::SpatialGrid::CellCoord
zorynth::physics::SpatialGrid::GetEntryCell(int entryIndex) const {
  return {m_entries[entryIndex].CellX, m_entries[entryIndex].CellY};
}

std::uint32_t zorynth::physics::SpatialGrid::HashCell(int cellX, int cellY) {
  const std::uint32_t hash = (static_cast<std::uint32_t>(cellX) * HashPrimeX) ^
                             (static_cast<std::uint32_t>(cellY) * HashPrimeY);
  return hash & static_cast<std::uint32_t>(BucketCount - 1);
}

zorynth::physics::SpatialGrid::CellCoord
zorynth::physics::SpatialGrid::ToCell(sf::Vector2f position) const {
  return {static_cast<int>(std::floor(position.x / m_cellSize)),
          static_cast<int>(std::floor(position.y / m_cellSize))};
}
