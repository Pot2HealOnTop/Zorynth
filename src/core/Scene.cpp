#include "core/Scene.h"
#include "assets/AssetManager.h"
#include "assets/SceneAsset.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"

void zorynth::Scene::Initialize(GameContext &context) {
  const AssetHandle<SceneAsset> scene =
      context.Assets.Load(catalog::ScenesMainScene.GetKey());
  scene->Spawn(m_world, context.Assets);

  m_world.GetCameras().SetDefaultPose({{0.f, 0.f}});
  m_world.Initialize(context);
  m_ui.Initialize(context);
  if (scene->GetUI().IsValid()) {
    m_ui.PushScreen(*scene->GetUI(), context.Assets);
  }
}

void zorynth::Scene::Update(GameContext &context) {
  m_ui.Update(context);
  m_world.Update(context);
}

void zorynth::Scene::Render(sf::RenderTarget &target) {
  m_world.Render(target);
  m_ui.Render(target);
}

void zorynth::Scene::CleanUp(GameContext &context) {
  m_ui.CleanUp(context);
  m_world.CleanUp(context);
}
