#include "core/Scene.h"
#include "entities/CameraFollower.h"
#include "entities/CloseRangeEnnemy.h"
#include "entities/SpriteEntity.h"
#include "entities/Wizard.h"

namespace {
constexpr int BackgroundSize = 32000;
constexpr int BackgroundZOrder = -1;
constexpr int TexelSize = 3;
constexpr int BackgroundTexels = (BackgroundSize + TexelSize - 1) / TexelSize;
} // namespace

void zorynth::Scene::Initialize(GameContext &context) {
  if (m_grassTexture.loadFromFile("assets/grass_tile_64.png")) {
    m_grassTexture.setRepeated(true);
    const Handle<SpriteEntity> background = m_world.Spawn<SpriteEntity>(
        m_grassTexture,
        sf::IntRect{{0, 0}, {BackgroundTexels, BackgroundTexels}});
    SpriteComponent &sprite = background.Get().GetSprite().Get();
    sprite.SetZOrder(BackgroundZOrder);
    sprite.SetTexelSize(static_cast<float>(TexelSize));
  }
  if (m_wizardTexture.loadFromFile("assets/wizard.png")) {
    const Handle<Wizard> wizard =
        m_world.Spawn<Wizard>(m_wizardTexture, sf::Vector2f{100.f, 100.f});
    // TODO: texture dédiée quand on aura un sprite d'ennemi
    const Handle<CloseRangeEnnemy> ennemy = m_world.Spawn<CloseRangeEnnemy>(
        m_wizardTexture, sf::Vector2f{600.f, 400.f});
    ennemy.Get().SetTarget(wizard.Get().GetComponent<Transform>());
    const Handle<CameraFollower> camera = m_world.Spawn<CameraFollower>();
    camera.Get().SetTarget(wizard.Get().GetComponent<Transform>());
  }
  m_world.GetCameras().SetDefaultPose({{0.f, 0.f}});
  m_world.Initialize(context);
}

void zorynth::Scene::Update(GameContext &context) { m_world.Update(context); }

void zorynth::Scene::Render(sf::RenderTarget &target) {
  m_world.Render(target);
}

void zorynth::Scene::CleanUp(GameContext &context) { m_world.CleanUp(context); }
