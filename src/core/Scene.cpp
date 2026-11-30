#include "core/Scene.h"
#include "entities/Wizard.h"

void zorynth::Scene::Initialize(GameContext &context) {
  if (m_wizardTexture.loadFromFile("assets/wizard.png")) {
    m_world.Spawn<Wizard>(m_wizardTexture, sf::Vector2f{100.f, 100.f});
  }
  m_world.Initialize(context);
}

void zorynth::Scene::Update(GameContext &context) { m_world.Update(context); }

void zorynth::Scene::Render(sf::RenderTarget &target) const {
  m_world.Render(target);
}

void zorynth::Scene::CleanUp(GameContext &context) { m_world.CleanUp(context); }
