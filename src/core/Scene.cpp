#include "core/Scene.h"
#include "assets/AssetManager.h"
#include "assets/SceneAsset.h"
#include "audio/MusicManager.h"
#include "core/GameContext.h"
#include "core/GlobalCommand.h"

namespace {
const sf::Time SceneMusicFade = sf::seconds(1.5f);
} // namespace

void zorynth::Scene::Initialize(GameContext &context,
                                AssetKey<SceneAsset> sceneKey) {
  const AssetHandle<SceneAsset> scene = context.Assets.Load(sceneKey);
  scene->Spawn(m_world, context.Assets);

  m_world.GetCameras().SetDefaultPose({{0.f, 0.f}});
  m_world.Initialize(context);
  m_ui.Initialize(context);
  if (scene->GetUI().IsValid()) {
    m_ui.PushScreen(*scene->GetUI(), context.Assets);
  }
  context.Music.CrossFadeTo(scene->GetMusic(), SceneMusicFade);
}

void zorynth::Scene::Update(GameContext &context) {
  m_ui.Update(context);
  m_world.Update(context);
  const CommandContext commandContext{m_world, m_ui, context.Scenes,
                                      context.Assets, context.DataSources};
  m_world.GetCommands().Execute(commandContext);
}

void zorynth::Scene::Render(sf::RenderTarget &target) {
  m_world.Render(target);
  m_ui.RenderOffscreen();
  m_ui.Render(target);
}

void zorynth::Scene::CleanUp(GameContext &context) {
  m_ui.CleanUp(context);
  m_world.CleanUp(context);
}
