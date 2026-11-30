#include "components/Transform.h"
#include "core/Fatal.h"

namespace {
constexpr sf::Vector2f Origin{0.f, 0.f};
constexpr sf::Vector2f AxisX{1.f, 0.f};
} // namespace

zorynth::Transform::~Transform() {
  DetachChildren();
  if (m_parent.IsValid()) {
    m_parent.Get().RemoveChild(*this);
  }
}

void zorynth::Transform::Initialize(const GameContext &) {}

void zorynth::Transform::Update(const GameContext &) {}

void zorynth::Transform::CleanUp(const GameContext &) {
  DetachChildren();
  SetParent({});
}

sf::Transform zorynth::Transform::Compose(sf::Vector2f position,
                                          sf::Angle rotation) {
  sf::Transform matrix;
  matrix.translate(position).rotate(rotation);
  return matrix;
}

sf::Vector2f zorynth::Transform::ExtractPosition(const sf::Transform &matrix) {
  return matrix.transformPoint(Origin);
}

sf::Angle zorynth::Transform::ExtractRotation(const sf::Transform &matrix) {
  const sf::Vector2f axisX =
      matrix.transformPoint(AxisX) - matrix.transformPoint(Origin);
  return axisX.angle().wrapSigned();
}

sf::Vector2f zorynth::Transform::GetLocalPosition() const {
  return ExtractPosition(m_local);
}

sf::Angle zorynth::Transform::GetLocalRotation() const {
  return ExtractRotation(m_local);
}

void zorynth::Transform::SetLocalPosition(sf::Vector2f position) {
  SetLocal(position, GetLocalRotation());
}

void zorynth::Transform::SetLocalRotation(sf::Angle rotation) {
  SetLocal(GetLocalPosition(), rotation);
}

void zorynth::Transform::SetLocal(sf::Vector2f position, sf::Angle rotation) {
  m_local = Compose(position, rotation);
  MarkWorldDirty();
}

const sf::Transform &zorynth::Transform::GetWorldMatrix() const {
  if (m_worldDirty) {
    m_world = m_parent.IsValid() ? m_parent.Get().GetWorldMatrix() * m_local
                                 : m_local;
    m_worldDirty = false;
  }
  return m_world;
}

sf::Vector2f zorynth::Transform::GetPosition() const {
  return ExtractPosition(GetWorldMatrix());
}

sf::Angle zorynth::Transform::GetRotation() const {
  return ExtractRotation(GetWorldMatrix());
}

void zorynth::Transform::SetPosition(sf::Vector2f position) {
  const sf::Vector2f local = m_parent.IsValid()
                                 ? m_parent.Get().InverseTransformPoint(position)
                                 : position;
  SetLocalPosition(local);
}

void zorynth::Transform::SetRotation(sf::Angle rotation) {
  const sf::Angle local =
      m_parent.IsValid() ? rotation - m_parent.Get().GetRotation() : rotation;
  SetLocalRotation(local);
}

void zorynth::Transform::Translate(sf::Vector2f worldDelta) {
  SetPosition(GetPosition() + worldDelta);
}

void zorynth::Transform::TranslateLocal(sf::Vector2f localDelta) {
  Translate(TransformDirection(localDelta));
}

void zorynth::Transform::Rotate(sf::Angle delta) {
  SetLocalRotation(GetLocalRotation() + delta);
}

sf::Vector2f zorynth::Transform::TransformPoint(sf::Vector2f localPoint) const {
  return GetWorldMatrix().transformPoint(localPoint);
}

sf::Vector2f
zorynth::Transform::InverseTransformPoint(sf::Vector2f worldPoint) const {
  return GetWorldMatrix().getInverse().transformPoint(worldPoint);
}

sf::Vector2f
zorynth::Transform::TransformDirection(sf::Vector2f localDirection) const {
  return localDirection.rotatedBy(GetRotation());
}

sf::Vector2f
zorynth::Transform::InverseTransformDirection(sf::Vector2f worldDirection) const {
  return worldDirection.rotatedBy(-GetRotation());
}

void zorynth::Transform::SetParent(Handle<Transform> parent,
                                   bool keepWorldTransform) {
  if (!parent.IsValid()) {
    parent.Reset();
  }
  if (parent == m_parent) {
    return;
  }
  if (parent.IsValid() && (parent == HandleOf(*this) ||
                           parent.Get().IsDescendantOf(HandleOf(*this)))) {
    Fatal("Transform::SetParent: would create a cycle");
  }

  const sf::Transform world = GetWorldMatrix();

  if (m_parent.IsValid()) {
    m_parent.Get().RemoveChild(*this);
  }

  m_parent = parent;
  if (m_parent.IsValid()) {
    m_parent.Get().AddChild(*this);
  }

  if (keepWorldTransform) {
    m_local = m_parent.IsValid()
                  ? m_parent.Get().GetWorldMatrix().getInverse() * world
                  : world;
  }
  MarkWorldDirty();
}

zorynth::Handle<zorynth::Transform>
zorynth::Transform::GetChild(std::size_t index) {
  return ChildAt(index);
}

zorynth::Handle<const zorynth::Transform>
zorynth::Transform::GetChild(std::size_t index) const {
  return ChildAt(index);
}

const zorynth::Handle<zorynth::Transform> &
zorynth::Transform::ChildAt(std::size_t index) const {
  if (index >= m_childCount) {
    Fatal("Transform::GetChild: index out of range");
  }
  return m_children[index];
}

bool zorynth::Transform::IsDescendantOf(Handle<const Transform> other) const {
  Handle<const Transform> ancestor = m_parent;
  while (ancestor.IsValid()) {
    if (ancestor == other) {
      return true;
    }
    ancestor = ancestor.Get().m_parent;
  }
  return false;
}

void zorynth::Transform::DetachChildren(bool keepWorldTransform) {
  while (m_childCount > 0) {
    m_childCount--;
    const Handle<Transform> handle = m_children[m_childCount];
    m_children[m_childCount].Reset();
    if (!handle.IsValid()) {
      continue;
    }
    Transform &child = handle.Get();
    if (keepWorldTransform) {
      child.m_local = GetWorldMatrix() * child.m_local;
    }
    child.m_parent.Reset();
    child.MarkWorldDirty();
  }
}

void zorynth::Transform::MarkWorldDirty() {
  if (m_worldDirty) {
    return;
  }
  m_worldDirty = true;
  for (std::size_t index = 0; index < m_childCount; index++) {
    if (m_children[index].IsValid()) {
      m_children[index].Get().MarkWorldDirty();
    }
  }
}

void zorynth::Transform::AddChild(Transform &child) {
  if (m_childCount >= MaxChildren) {
    Fatal("Transform::AddChild: child capacity exceeded");
  }
  const Handle<Transform> handle = HandleOf(child);
  m_children[m_childCount] = handle;
  m_childCount++;
}

void zorynth::Transform::RemoveChild(const Transform &child) {
  for (std::size_t index = 0; index < m_childCount; index++) {
    if (m_children[index].GetId() == child.GetId()) {
      for (std::size_t next = index + 1; next < m_childCount; next++) {
        m_children[next - 1] = m_children[next];
      }
      m_childCount--;
      m_children[m_childCount].Reset();
      return;
    }
  }
  Fatal("Transform::RemoveChild: not a child");
}
