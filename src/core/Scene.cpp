#include "core/Scene.h"
#include "entities/CameraFollower.h"
#include "entities/CloseRangeEnnemy.h"
#include "entities/Wizard.h"

void zorynth::Scene::Initialize(GameContext &context) {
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
