#include "ui/UIWorldView.h"
#include "assets/EntityAsset.h"
#include "assets/SceneAsset.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "ui/UIElementType.h"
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
    if (m_shownEntity.IsValid()) {
      m_world->Spawn(m_shownEntity);
    }
    if (m_shownScene.IsValid()) {
      m_shownScene->Spawn(*m_world, context.Assets);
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
  m_texture.display();
  m_hasRendered = true;
}

bool zorynth::UIWorldView::OnPointerPressed(sf::Vector2f point) {
  if (m_world == nullptr) {
    return false;
  }
  m_pressPoint = point;
  m_pressCameraPosition = m_camera.GetPosition();
  return true;
}

void zorynth::UIWorldView::OnPointerDragged(sf::Vector2f point) {
  m_camera.SetPosition(m_pressCameraPosition -
                       (point - m_pressPoint) / m_camera.GetZoom());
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
