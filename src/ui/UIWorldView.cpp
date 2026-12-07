#include "ui/UIWorldView.h"
#include "assets/EntityAsset.h"
#include "assets/SceneAsset.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <cmath>

namespace {
REGISTER_UI_ELEMENT(UIWorldView);

zorynth::GameContext CreateViewContext(const zorynth::GameContext &context,
                                       zorynth::World &world) {
  return zorynth::CreateWorldContext(context.ElapsedTime, world, context.Input,
                                     context.Assets, context.DataSources);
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

void zorynth::UIWorldView::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("show_debug", m_isShowingDebug);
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
  if (!m_isDragging) {
    PickEntity(m_pressPoint);
  }
  m_isMovingEntity = false;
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
  if (GetRect().size.x <= 0.f || GetRect().size.y <= 0.f) {
    return;
  }
  const sf::Vector2f worldPoint = ToWorldPoint(point);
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
  if (bestIndex >= 0) {
    m_pickedEntityId = m_sceneDirectory.GetId(bestIndex);
    m_hasPickedEntity = true;
  }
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
