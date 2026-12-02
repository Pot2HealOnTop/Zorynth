#ifndef __SPATIAL_GRID
#define __SPATIAL_GRID

#include "physics/Geometry.h"
#include <cstddef>
#include <cstdint>

namespace zorynth::physics {
// Grille uniforme hachée : chaque cellule occupée est une liste chaînée
// d'entrées stockées dans un tableau plat. Les éléments sont des index
// fournis par l'appelant (inférieurs à MaxItems).
class SpatialGrid {
public:
  static constexpr std::size_t MaxItems = 4608;
  static constexpr std::size_t MaxEntries = 16384;
  static constexpr std::size_t BucketCount = 4096;

  struct CellCoord {
    int X = 0;
    int Y = 0;
  };

  SpatialGrid();
  SpatialGrid(const SpatialGrid &) = delete;
  SpatialGrid &operator=(const SpatialGrid &) = delete;

  void SetCellSize(float cellSize);
  float GetCellSize() const { return m_cellSize; }

  void Clear();
  void Insert(std::uint32_t item, const Aabb &bounds);

  // Renvoie chaque élément au plus une fois, sans filtrage par AABB exacte.
  int Query(const Aabb &bounds, std::uint32_t *outItems, int capacity);

  int GetEntryCount() const { return m_entryCount; }
  CellCoord GetEntryCell(int entryIndex) const;

private:
  struct Entry {
    int CellX = 0;
    int CellY = 0;
    std::uint32_t Item = 0;
    int Next = -1;
  };

  static std::uint32_t HashCell(int cellX, int cellY);
  CellCoord ToCell(sf::Vector2f position) const;

  float m_cellSize = 128.f;
  int m_bucketHeads[BucketCount]{};
  Entry m_entries[MaxEntries]{};
  int m_entryCount = 0;
  std::uint32_t m_itemQueryStamps[MaxItems]{};
  std::uint32_t m_queryStamp = 0;
};
} // namespace zorynth::physics

#endif // __SPATIAL_GRID
