#include "ui/UIWorldView.h"
#include "assets/EntityAsset.h"
#include "assets/SceneAsset.h"
#include "components/RenderableComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <cmath>

namespace {
REGISTER_UI_ELEMENT(UIWorldView);

zorynth::GameContext CreateViewContext(const zorynth::GameContext &context,
                                       zorynth::World &world) {
  return zorynth::CreateWorldContext(context.ElapsedTime, world, context.Input,
                                     context.Assets, context.DataSources,
                                     context.Scenes, context.Time,
                                     context.Sounds, context.Music);
}

float RoundScale(float value, float step) {
  const float magnitude =
      std::fmax(step, std::round(std::abs(value) / step) * step);
  return std::copysign(magnitude, value);
}
} // namespace

zorynth::UIWorldView::UIWorldView() = default;

zorynth::UIWorldView::~UIWorldView() = default;

zorynth::World &zorynth::UIWorldView::GetWorld() {
  if (m_world == nullptr) {
    Fatal("UIWorldView::GetWorld: view is not initialized");
  }
  return *m_world;
}

void zorynth::UIWorldView::ShowEntity(const AssetHandle<EntityAsset> &asset) {
  m_shownEntity = asset;
  m_shownScene.Reset();
  m_hasShownContentChanged = true;
}

void zorynth::UIWorldView::ShowScene(const AssetHandle<SceneAsset> &asset) {
  m_shownScene = asset;
  m_shownEntity.Reset();
  m_hasShownContentChanged = true;
}

bool zorynth::UIWorldView::ConsumePickedEntity(std::string &id) {
  if (!m_hasPickedEntity) {
    return false;
  }
  m_hasPickedEntity = false;
  id = m_pickedEntityId;
  return true;
}

void zorynth::UIWorldView::SetSelectedEntity(std::string_view id) {
  m_selectedEntityId = id;
}

bool zorynth::UIWorldView::ConsumeMovedEntity(std::string &id,
                                              sf::Vector2f &localPosition) {
  if (!m_hasMovedEntity) {
    return false;
  }
  m_hasMovedEntity = false;
  id = m_movedEntityId;
  localPosition = m_movedEntityPosition;
  return true;
}

bool zorynth::UIWorldView::ConsumeRotatedEntity(std::string &id,
                                                sf::Angle &localRotation) {
  if (!m_hasRotatedEntity) {
    return false;
  }
  m_hasRotatedEntity = false;
  id = m_rotatedEntityId;
  localRotation = m_rotatedEntityRotation;
  return true;
}

bool zorynth::UIWorldView::ConsumeScaledEntity(std::string &id,
                                               sf::Vector2f &localScale) {
  if (!m_hasScaledEntity) {
    return false;
  }
  m_hasScaledEntity = false;
  id = m_scaledEntityId;
  localScale = m_scaledEntityScale;
  return true;
}

void zorynth::UIWorldView::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("show_debug", m_isShowingDebug);
  visitor.Field("simulate", m_isSimulating);
}

void zorynth::UIWorldView::OnInitialize(const GameContext &context) {
  m_world = std::make_unique<World>(context.Assets);
#ifdef ZORYNTH_DEBUG
  m_world->GetPhysics().SetDebugDrawEnabled(m_isShowingDebug);
#endif
}

void zorynth::UIWorldView::OnUpdate(const GameContext &context) {
  GameContext worldContext = CreateViewContext(context, *m_world);
  if (m_hasShownContentChanged) {
    m_hasShownContentChanged = false;
    m_world->CleanUp(worldContext);
    m_sceneDirectory = EntityDirectory{};
    if (m_shownEntity.IsValid()) {
      m_world->Spawn(m_shownEntity);
    }
    if (m_shownScene.IsValid()) {
      m_shownScene->Spawn(*m_world, context.Assets, m_sceneDirectory);
    }
  }
  m_world->Initialize(worldContext);
  if (m_isSimulating) {
    m_world->Update(worldContext);
  }
}

void zorynth::UIWorldView::OnCleanUp(const GameContext &context) {
  GameContext worldContext = CreateViewContext(context, *m_world);
  m_world->CleanUp(worldContext);
}

void zorynth::UIWorldView::OnRenderOffscreen() {
  if (m_world == nullptr) {
    return;
  }
  const sf::Vector2u size(GetRect().size);
  if (size.x == 0 || size.y == 0) {
    return;
  }
  if (m_texture.getSize() != size && !m_texture.resize(size)) {
    Fatal("UIWorldView::OnRenderOffscreen: cannot create the render texture");
  }
  m_texture.clear();
  m_world->Render(m_texture, m_camera.MakeView(sf::Vector2f(size)));
  DrawGizmo();
  m_texture.display();
  m_hasRendered = true;
}

bool zorynth::UIWorldView::OnPointerPressed(sf::Vector2f point) {
  if (m_world == nullptr) {
    return false;
  }
  m_pressPoint = point;
  m_pressCameraPosition = m_camera.GetPosition();
  m_isDragging = false;
  m_isRotatingEntity = IsOnRotationHandle(point);
  if (m_isRotatingEntity) {
    m_rotateOffset = FindSelectedTransform().Get().GetRotation() -
                     ComputePointerAngle(point);
    return true;
  }
  m_isScalingEntity = IsOnScaleHandle(point);
  if (m_isScalingEntity) {
    m_scaleStartDistance = ComputePointerDistance(point);
    m_scaleStartLocal = FindSelectedTransform().Get().GetLocalScale();
    return true;
  }
  m_isMovingEntity = IsOnGizmo(point);
  if (m_isMovingEntity) {
    m_moveOffset =
        FindSelectedTransform().Get().GetPosition() - ToWorldPoint(point);
  }
  return true;
}

void zorynth::UIWorldView::OnPointerDragged(sf::Vector2f point) {
  if (!m_isDragging && (point - m_pressPoint).length() <= ClickTolerance) {
    return;
  }
  m_isDragging = true;
  if (m_isRotatingEntity) {
    RotateSelectedEntity(point);
    return;
  }
  if (m_isScalingEntity) {
    ScaleSelectedEntity(point);
    return;
  }
  if (m_isMovingEntity) {
    MoveSelectedEntity(point);
    return;
  }
  m_camera.SetPosition(m_pressCameraPosition -
                       (point - m_pressPoint) / m_camera.GetZoom());
}

void zorynth::UIWorldView::OnPointerReleased() {
  const Handle<Transform> transform = FindSelectedTransform();
  if (m_isMovingEntity && m_isDragging && transform.IsValid()) {
    m_movedEntityId = m_selectedEntityId;
    m_movedEntityPosition = transform.Get().GetLocalPosition();
    m_hasMovedEntity = true;
  }
  if (m_isRotatingEntity && m_isDragging && transform.IsValid()) {
    m_rotatedEntityId = m_selectedEntityId;
    m_rotatedEntityRotation = transform.Get().GetLocalRotation();
    m_hasRotatedEntity = true;
  }
  if (m_isScalingEntity && m_isDragging && transform.IsValid()) {
    m_scaledEntityId = m_selectedEntityId;
    m_scaledEntityScale = transform.Get().GetLocalScale();
    m_hasScaledEntity = true;
  }
  if (!m_isDragging) {
    PickEntity(m_pressPoint);
  }
  m_isMovingEntity = false;
  m_isRotatingEntity = false;
  m_isScalingEntity = false;
}

bool zorynth::UIWorldView::OnScroll(float delta) {
  if (m_world == nullptr) {
    return false;
  }
  float zoom = m_camera.GetZoom() * std::pow(ZoomStep, delta);
  if (zoom < MinZoom) {
    zoom = MinZoom;
  }
  if (zoom > MaxZoom) {
    zoom = MaxZoom;
  }
  m_camera.SetZoom(zoom);
  return true;
}

void zorynth::UIWorldView::DrawSelf(sf::RenderTarget &target,
                                    sf::RenderStates states) const {
  if (!m_hasRendered) {
    return;
  }
  sf::Sprite sprite(m_texture.getTexture());
  sprite.setPosition(GetRect().position);
  target.draw(sprite, states);
}

sf::Vector2f zorynth::UIWorldView::ToWorldPoint(sf::Vector2f point) const {
  const sf::FloatRect rect = GetRect();
  const sf::Vector2f local = point - rect.position;
  const sf::Vector2f normalized(2.f * local.x / rect.size.x - 1.f,
                                1.f - 2.f * local.y / rect.size.y);
  return m_camera.MakeView(rect.size).getInverseTransform().transformPoint(
      normalized);
}

void zorynth::UIWorldView::PickEntity(sf::Vector2f point) {
  const std::string id = FindEntityIdAt(point);
  if (!id.empty()) {
    m_pickedEntityId = id;
    m_hasPickedEntity = true;
  }
}

std::string zorynth::UIWorldView::FindEntityIdAt(sf::Vector2f point) const {
  if (GetRect().size.x <= 0.f || GetRect().size.y <= 0.f) {
    return {};
  }
  const sf::Vector2f worldPoint = ToWorldPoint(point);
  int pickedIndex = FindEntityByOrigin(worldPoint);
  if (pickedIndex < 0) {
    pickedIndex = FindEntityByVisual(worldPoint);
  }
  if (pickedIndex < 0) {
    return {};
  }
  return std::string(m_sceneDirectory.GetId(pickedIndex));
}

int zorynth::UIWorldView::FindEntityByOrigin(sf::Vector2f worldPoint) const {
  float bestDistance = PickRadius / m_camera.GetZoom();
  int bestIndex = -1;
  for (int index = 0; index < m_sceneDirectory.GetCount(); index++) {
    const Handle<Entity> entity = m_sceneDirectory.GetEntity(index);
    if (!entity.IsValid()) {
      continue;
    }
    const Handle<Transform> transform = entity.Get().GetComponent<Transform>();
    if (!transform.IsValid()) {
      continue;
    }
    const float distance =
        (transform.Get().GetPosition() - worldPoint).length();
    if (distance < bestDistance) {
      bestDistance = distance;
      bestIndex = index;
    }
  }
  return bestIndex;
}

int zorynth::UIWorldView::FindEntityByVisual(sf::Vector2f worldPoint) const {
  int bestIndex = -1;
  int bestZOrder = 0;
  float bestArea = 0.f;
  for (int index = 0; index < m_sceneDirectory.GetCount(); index++) {
    const Handle<Entity> entity = m_sceneDirectory.GetEntity(index);
    if (!entity.IsValid()) {
      continue;
    }
    const Handle<RenderableComponent> renderable =
        entity.Get().GetComponent<RenderableComponent>();
    if (!renderable.IsValid() || !renderable.Get().IsVisible()) {
      continue;
    }
    const sf::FloatRect bounds = renderable.Get().GetWorldBounds();
    if (!bounds.contains(worldPoint)) {
      continue;
    }
    const int zOrder = renderable.Get().GetZOrder();
    const float area = bounds.size.x * bounds.size.y;
    const bool isAbove = bestIndex < 0 || zOrder > bestZOrder;
    const bool isSmallerAtSameLevel = zOrder == bestZOrder && area < bestArea;
    if (isAbove || isSmallerAtSameLevel) {
      bestIndex = index;
      bestZOrder = zOrder;
      bestArea = area;
    }
  }
  return bestIndex;
}

zorynth::Handle<zorynth::Transform>
zorynth::UIWorldView::FindSelectedTransform() const {
  if (m_selectedEntityId.empty()) {
    return {};
  }
  const Handle<Entity> entity = m_sceneDirectory.Find(m_selectedEntityId);
  if (!entity.IsValid()) {
    return {};
  }
  return entity.Get().GetComponent<Transform>();
}

void zorynth::UIWorldView::DrawSelectionBounds() {
  const Handle<Entity> entity = m_sceneDirectory.Find(m_selectedEntityId);
  if (!entity.IsValid()) {
    return;
  }
  const Handle<RenderableComponent> renderable =
      entity.Get().GetComponent<RenderableComponent>();
  if (!renderable.IsValid() || !renderable.Get().IsVisible()) {
    return;
  }
  const sf::FloatRect bounds = renderable.Get().GetWorldBounds();
  sf::RectangleShape outline(bounds.size);
  outline.setPosition(bounds.position);
  outline.setFillColor(sf::Color::Transparent);
  outline.setOutlineColor(SelectionOutlineColor);
  outline.setOutlineThickness(SelectionOutlineThickness / m_camera.GetZoom());
  m_texture.draw(outline);
}

void zorynth::UIWorldView::DrawGizmo() {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid()) {
    return;
  }
  const float size = GizmoSize / m_camera.GetZoom();
  sf::RectangleShape handle({size, size});
  handle.setOrigin({size / 2.f, size / 2.f});
  handle.setPosition(transform.Get().GetPosition());
  handle.setFillColor(GizmoFillColor);
  handle.setOutlineColor(GizmoOutlineColor);
  handle.setOutlineThickness(1.f / m_camera.GetZoom());
  m_texture.draw(handle);
  DrawSelectionBounds();
  DrawRotationHandle(transform.Get());
  DrawScaleHandle(transform.Get());
}

bool zorynth::UIWorldView::IsOnGizmo(sf::Vector2f point) const {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid() || GetRect().size.x <= 0.f ||
      GetRect().size.y <= 0.f) {
    return false;
  }
  const sf::Vector2f offset =
      (ToWorldPoint(point) - transform.Get().GetPosition()) *
      m_camera.GetZoom();
  return std::abs(offset.x) <= GizmoSize / 2.f &&
         std::abs(offset.y) <= GizmoSize / 2.f;
}

void zorynth::UIWorldView::MoveSelectedEntity(sf::Vector2f point) {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid()) {
    return;
  }
  Transform &moved = transform.Get();
  moved.SetPosition(ToWorldPoint(point) + m_moveOffset);
  const sf::Vector2f local = moved.GetLocalPosition();
  moved.SetLocalPosition({std::round(local.x), std::round(local.y)});
  m_world->GetPhysics().SyncPosesFromTransforms();
}

sf::Vector2f zorynth::UIWorldView::GetRotationHandlePosition(
    const Transform &transform) const {
  return transform.GetPosition() +
         sf::Vector2f(RotationHandleDistance / m_camera.GetZoom(),
                      transform.GetRotation());
}

void zorynth::UIWorldView::DrawRotationHandle(const Transform &transform) {
  const sf::Vector2f handlePosition = GetRotationHandlePosition(transform);
  const sf::Vertex line[] = {{transform.GetPosition(), GizmoOutlineColor},
                             {handlePosition, GizmoOutlineColor}};
  m_texture.draw(line, 2, sf::PrimitiveType::Lines);
  const float radius = RotationHandleRadius / m_camera.GetZoom();
  sf::CircleShape handle(radius);
  handle.setOrigin({radius, radius});
  handle.setPosition(handlePosition);
  handle.setFillColor(GizmoFillColor);
  handle.setOutlineColor(GizmoOutlineColor);
  handle.setOutlineThickness(1.f / m_camera.GetZoom());
  m_texture.draw(handle);
}

bool zorynth::UIWorldView::IsOnRotationHandle(sf::Vector2f point) const {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid()) {
    return false;
  }
  const sf::Vector2f offset =
      ToWorldPoint(point) - GetRotationHandlePosition(transform.Get());
  return offset.length() * m_camera.GetZoom() <= RotationHandleRadius;
}

sf::Angle zorynth::UIWorldView::ComputePointerAngle(sf::Vector2f point) const {
  const sf::Vector2f offset =
      ToWorldPoint(point) - FindSelectedTransform().Get().GetPosition();
  if (offset == sf::Vector2f{}) {
    return sf::Angle::Zero;
  }
  return offset.angle();
}

void zorynth::UIWorldView::RotateSelectedEntity(sf::Vector2f point) {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid()) {
    return;
  }
  Transform &rotated = transform.Get();
  rotated.SetRotation(ComputePointerAngle(point) + m_rotateOffset);
  const float localDegrees =
      rotated.GetLocalRotation().wrapSigned().asDegrees();
  rotated.SetLocalRotation(sf::degrees(std::round(localDegrees)));
  m_world->GetPhysics().SyncPosesFromTransforms();
}

sf::Vector2f
zorynth::UIWorldView::GetScaleHandlePosition(const Transform &transform) const {
  return transform.GetPosition() +
         sf::Vector2f(ScaleHandleDistance / m_camera.GetZoom(),
                      transform.GetRotation() + sf::degrees(90.f));
}

void zorynth::UIWorldView::DrawScaleHandle(const Transform &transform) {
  const sf::Vector2f handlePosition = GetScaleHandlePosition(transform);
  const sf::Vertex line[] = {{transform.GetPosition(), GizmoOutlineColor},
                             {handlePosition, GizmoOutlineColor}};
  m_texture.draw(line, 2, sf::PrimitiveType::Lines);
  const float size = ScaleHandleSize / m_camera.GetZoom();
  sf::RectangleShape handle({size, size});
  handle.setOrigin({size / 2.f, size / 2.f});
  handle.setPosition(handlePosition);
  handle.setRotation(transform.GetRotation());
  handle.setFillColor(GizmoFillColor);
  handle.setOutlineColor(GizmoOutlineColor);
  handle.setOutlineThickness(1.f / m_camera.GetZoom());
  m_texture.draw(handle);
}

bool zorynth::UIWorldView::IsOnScaleHandle(sf::Vector2f point) const {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid()) {
    return false;
  }
  const sf::Vector2f offset =
      ToWorldPoint(point) - GetScaleHandlePosition(transform.Get());
  return offset.length() * m_camera.GetZoom() <= ScaleHandleSize / 2.f;
}

float zorynth::UIWorldView::ComputePointerDistance(sf::Vector2f point) const {
  return (ToWorldPoint(point) - FindSelectedTransform().Get().GetPosition())
      .length();
}

void zorynth::UIWorldView::ScaleSelectedEntity(sf::Vector2f point) {
  const Handle<Transform> transform = FindSelectedTransform();
  if (!transform.IsValid() || m_scaleStartDistance <= 0.f) {
    return;
  }
  const float ratio = ComputePointerDistance(point) / m_scaleStartDistance;
  const sf::Vector2f scaled = m_scaleStartLocal * ratio;
  transform.Get().SetLocalScale(
      {RoundScale(scaled.x, ScaleStep), RoundScale(scaled.y, ScaleStep)});
  m_world->GetPhysics().SyncPosesFromTransforms();
}
