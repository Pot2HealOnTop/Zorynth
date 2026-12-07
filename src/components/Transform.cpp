#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

namespace {
constexpr sf::Vector2f Origin{0.f, 0.f};
constexpr sf::Vector2f AxisX{1.f, 0.f};
constexpr sf::Vector2f AxisY{0.f, 1.f};
#ifdef ZORYNTH_DEBUG
constexpr float DebugAxisLength = 16.f;
#endif

REGISTER_COMPONENT(Transform);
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

sf::Vector2f zorynth::Transform::ExtractPosition(const sf::Transform &matrix) {
  return matrix.transformPoint(Origin);
}

sf::Angle zorynth::Transform::ExtractRotation(const sf::Transform &matrix) {
  const sf::Vector2f axisX =
      matrix.transformPoint(AxisX) - matrix.transformPoint(Origin);
  return axisX.angle().wrapSigned();
}

sf::Vector2f
zorynth::Transform::ExtractLossyScale(const sf::Transform &matrix) {
  const sf::Angle rotation = ExtractRotation(matrix);
  const sf::Vector2f axisX =
      matrix.transformPoint(AxisX) - matrix.transformPoint(Origin);
  const sf::Vector2f axisY =
      matrix.transformPoint(AxisY) - matrix.transformPoint(Origin);
  return {axisX.rotatedBy(-rotation).x, axisY.rotatedBy(-rotation).y};
}

#ifdef ZORYNTH_DEBUG
void zorynth::Transform::DrawDebug(sf::RenderTarget &target) const {
  const sf::Vector2f position = GetPosition();
  debug::DrawArrow(target, position,
                   position + TransformDirection(AxisX) * DebugAxisLength,
                   sf::Color::Red);
  debug::DrawArrow(target, position,
                   position + TransformDirection(AxisY) * DebugAxisLength,
                   sf::Color::Green);
}
#endif

void zorynth::Transform::Describe(FieldVisitor &visitor) {
  sf::Vector2f position = GetLocalPosition();
  sf::Angle rotation = GetLocalRotation();
  sf::Vector2f scale = GetLocalScale();
  visitor.Field("position", position);
  visitor.Field("rotation", rotation);
  visitor.Field("scale", scale);
  SetLocal(position, rotation, scale);
}

void zorynth::Transform::SetLocalPosition(sf::Vector2f position) {
  m_local.setPosition(position);
  MarkWorldDirty();
}

void zorynth::Transform::SetLocalRotation(sf::Angle rotation) {
  m_local.setRotation(rotation);
  MarkWorldDirty();
}

void zorynth::Transform::SetLocalScale(sf::Vector2f scale) {
  m_local.setScale(scale);
  MarkWorldDirty();
}

void zorynth::Transform::SetLocal(sf::Vector2f position, sf::Angle rotation) {
  SetLocal(position, rotation, GetLocalScale());
}

void zorynth::Transform::SetLocal(sf::Vector2f position, sf::Angle rotation,
                                  sf::Vector2f scale) {
  m_local.setPosition(position);
  m_local.setRotation(rotation);
  m_local.setScale(scale);
  MarkWorldDirty();
}

void zorynth::Transform::SetLocalMatrix(const sf::Transform &matrix) {
  SetLocal(ExtractPosition(matrix), ExtractRotation(matrix),
           ExtractLossyScale(matrix));
}

const sf::Transform &zorynth::Transform::GetWorldMatrix() const {
  if (m_worldDirty) {
    m_world = m_parent.IsValid()
                  ? m_parent.Get().GetWorldMatrix() * GetLocalMatrix()
                  : GetLocalMatrix();
    m_worldDirty = false;
  }
  return m_world;
}

const sf::Transform &zorynth::Transform::GetInverseWorldMatrix() const {
  if (m_inverseWorldDirty) {
    m_inverseWorld = GetWorldMatrix().getInverse();
    m_inverseWorldDirty = false;
  }
  return m_inverseWorld;
}

sf::Vector2f zorynth::Transform::GetPosition() const {
  return ExtractPosition(GetWorldMatrix());
}

sf::Angle zorynth::Transform::GetRotation() const {
  return ExtractRotation(GetWorldMatrix());
}

sf::Vector2f zorynth::Transform::GetLossyScale() const {
  return ExtractLossyScale(GetWorldMatrix());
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

void zorynth::Transform::Scale(sf::Vector2f factor) {
  SetLocalScale(GetLocalScale().componentWiseMul(factor));
}

sf::Vector2f zorynth::Transform::TransformPoint(sf::Vector2f localPoint) const {
  return GetWorldMatrix().transformPoint(localPoint);
}

sf::Vector2f
zorynth::Transform::InverseTransformPoint(sf::Vector2f worldPoint) const {
  return GetInverseWorldMatrix().transformPoint(worldPoint);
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
    SetLocalMatrix(m_parent.IsValid()
                       ? m_parent.Get().GetInverseWorldMatrix() * world
                       : world);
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
      child.SetLocalMatrix(GetWorldMatrix() * child.GetLocalMatrix());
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
  m_inverseWorldDirty = true;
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
