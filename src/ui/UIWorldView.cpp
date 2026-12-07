#include "ui/UIWorldView.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/View.hpp>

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

void zorynth::UIWorldView::OnInitialize(const GameContext &context) {
  m_world = std::make_unique<World>(context.Assets);
}

void zorynth::UIWorldView::OnUpdate(const GameContext &context) {
  GameContext worldContext = CreateViewContext(context, *m_world);
  m_world->Initialize(worldContext);
}

void zorynth::UIWorldView::OnCleanUp(const GameContext &context) {
  GameContext worldContext = CreateViewContext(context, *m_world);
  m_world->CleanUp(worldContext);
}

void zorynth::UIWorldView::DrawSelf(sf::RenderTarget &target,
                                    sf::RenderStates states) const {
  if (m_world == nullptr) {
    return;
  }
  const sf::FloatRect area = states.transform.transformRect(GetRect());
  const sf::Vector2i topLeft = target.mapCoordsToPixel(area.position);
  const sf::Vector2i bottomRight =
      target.mapCoordsToPixel(area.position + area.size);
  const sf::Vector2f pixelSize(bottomRight - topLeft);
  if (pixelSize.x <= 0.f || pixelSize.y <= 0.f) {
    return;
  }
  const sf::Vector2f targetSize(target.getSize());
  const sf::View previousView = target.getView();
  sf::View view = m_world->GetCameras().GetCamera().MakeView(pixelSize);
  view.setViewport(
      sf::FloatRect(sf::Vector2f(topLeft).componentWiseDiv(targetSize),
                    pixelSize.componentWiseDiv(targetSize)));
  view.setScissor(previousView.getScissor());
  m_world->Render(target, view);
  target.setView(previousView);
}
