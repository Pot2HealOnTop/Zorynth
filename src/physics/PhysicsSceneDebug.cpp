#include "physics/PhysicsScene.h"

namespace {
using zorynth::physics::Aabb;
using zorynth::physics::DebugColor;
using zorynth::physics::IDebugRenderer;
using zorynth::physics::Shape;
using zorynth::physics::ShapeType;

constexpr float ContactNormalLength = 16.f;
constexpr int AabbCornerCount = 4;
constexpr int ObbCornerCount = 4;

const DebugColor StaticColor{120, 140, 170, 255};
const DebugColor MovableColor{80, 220, 100, 255};
const DebugColor SleepingColor{90, 90, 90, 255};
const DebugColor TriggerColor{240, 210, 60, 255};
const DebugColor ContactColor{240, 70, 70, 255};
const DebugColor DisabledColor{60, 60, 60, 120};
const DebugColor BoundsColor{200, 200, 200, 90};
const DebugColor NormalColor{255, 140, 0, 255};
const DebugColor StaticCellColor{70, 90, 160, 70};
const DebugColor DynamicCellColor{70, 160, 90, 70};
const DebugColor RegionColor{80, 200, 255, 255};

void DrawAabb(IDebugRenderer &renderer, const Aabb &aabb, DebugColor color) {
  const sf::Vector2f corners[AabbCornerCount] = {
      aabb.Min,
      {aabb.Max.x, aabb.Min.y},
      aabb.Max,
      {aabb.Min.x, aabb.Max.y}};
  renderer.DrawPolygon(corners, AabbCornerCount, color);
}

void DrawShape(IDebugRenderer &renderer, const Shape &shape,
               DebugColor color) {
  switch (shape.Type) {
  case ShapeType::Circle:
    renderer.DrawCircle(shape.AsCircle.Center, shape.AsCircle.Radius, color);
    break;
  case ShapeType::Capsule: {
    const zorynth::physics::Capsule &capsule = shape.AsCapsule;
    renderer.DrawCircle(capsule.A, capsule.Radius, color);
    renderer.DrawCircle(capsule.B, capsule.Radius, color);
    const sf::Vector2f segment = capsule.B - capsule.A;
    if (segment.lengthSquared() > 0.f) {
      const sf::Vector2f offset =
          segment.normalized().perpendicular() * capsule.Radius;
      renderer.DrawSegment(capsule.A + offset, capsule.B + offset, color);
      renderer.DrawSegment(capsule.A - offset, capsule.B - offset, color);
    }
    break;
  }
  case ShapeType::Obb: {
    sf::Vector2f corners[ObbCornerCount];
    zorynth::physics::ComputeObbVertices(shape.AsObb, corners);
    renderer.DrawPolygon(corners, ObbCornerCount, color);
    break;
  }
  }
}

void DrawCells(IDebugRenderer &renderer,
               const zorynth::physics::SpatialGrid &grid, DebugColor color) {
  const float cellSize = grid.GetCellSize();
  for (int index = 0; index < grid.GetEntryCount(); index++) {
    const zorynth::physics::SpatialGrid::CellCoord cell =
        grid.GetEntryCell(index);
    const sf::Vector2f min{static_cast<float>(cell.X) * cellSize,
                           static_cast<float>(cell.Y) * cellSize};
    DrawAabb(renderer, {min, min + sf::Vector2f{cellSize, cellSize}}, color);
  }
}
} // namespace

void zorynth::physics::PhysicsScene::DrawDebug(
    IDebugRenderer &renderer, const DebugDrawOptions &options) const {
  if (options.DrawGrid) {
    DrawCells(renderer, m_staticGrid, StaticCellColor);
    DrawCells(renderer, m_dynamicGrid, DynamicCellColor);
  }

  if (options.DrawShapes || options.DrawBounds) {
    const std::uint32_t *lists[] = {m_staticSlots, m_movableSlots};
    const int counts[] = {m_staticCount, m_movableCount};
    for (int list = 0; list < 2; list++) {
      for (int index = 0; index < counts[list]; index++) {
        const std::uint32_t slot = lists[list][index];
        DebugColor color = IsMovable(slot) ? MovableColor : StaticColor;
        if (m_isTrigger[slot]) {
          color = TriggerColor;
        }
        if (m_isInContact[slot]) {
          color = ContactColor;
        }
        if (m_isSleeping[slot]) {
          color = SleepingColor;
        }
        if (!m_isEnabled[slot]) {
          color = DisabledColor;
        }
        if (options.DrawShapes) {
          DrawShape(renderer, m_worldShapes[slot], color);
        }
        if (options.DrawBounds) {
          DrawAabb(renderer, m_bounds[slot], BoundsColor);
        }
      }
    }
  }

  if (options.DrawContacts) {
    const ContactTable &contacts = *m_previousContacts;
    for (int index = 0; index < contacts.GetSlotCount(); index++) {
      if (!contacts.IsUsed(index)) {
        continue;
      }
      const Manifold &contact = contacts.GetRecord(index).Contact;
      renderer.DrawPoint(contact.Point, ContactColor);
      renderer.DrawSegment(contact.Point,
                           contact.Point + contact.Normal * ContactNormalLength,
                           NormalColor);
    }
  }

  if (options.DrawActiveRegion && m_hasActiveRegion) {
    DrawAabb(renderer, m_activeRegion, RegionColor);
  }
}
