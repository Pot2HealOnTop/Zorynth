#include "core/Game.h"
#include "assets/DataSourcesAsset.h"
#include "assets/UIAsset.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <cstddef>

namespace {
#ifdef ZORYNTH_EDITOR
constexpr sf::Vector2u WindowSize{1600, 900};
#else
constexpr sf::Vector2u WindowSize{800, 800};
#endif
} // namespace

zorynth::Game::Game(AssetKey<SceneAsset> startScene) : 
m_startScene(startScene),
m_window(),
m_frameClock(), 
m_inputManager(),
m_assets(),
m_dataSources(),
m_sceneLoader(),
m_timeScaler(),
m_sounds(),
m_music(),
m_scene() {}

zorynth::Game::~Game() {}

void zorynth::Game::Initialize() {
  m_window.create(sf::VideoMode(WindowSize), "Zorynth");
  m_assets.RegisterCatalog();
  LoadSharedSources();
  m_frameClock.restart();
  LoadScene(m_startScene);
}

void zorynth::Game::Update() {
  while (m_window.isOpen()) {
    GameContext context = CreateContext();
    while (const std::optional event = m_window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        m_window.close();
      }
      m_inputManager.HandleEvent(*event);
    }

    m_inputManager.Update(m_window);
#ifdef ZORYNTH_DEBUG
    if (m_inputManager.GetDebugActionMap().ToggleUIDemo.IsPressedThisFrame()) {
      ToggleUIDemo();
    }
#endif
    m_scene->Update(context);
    m_sounds.Update();
    m_music.Update();

    m_window.clear();
    m_scene->Render(m_window);
    m_window.display();

    ApplyPendingSceneLoad();
    m_dataSources.CollectUnused();
    CloseWhenQuitRequested();
  }
}

void zorynth::Game::LoadScene(AssetKey<SceneAsset> sceneKey) {
  if (m_scene) {
    GameContext context = CreateContext();
    m_scene->CleanUp(context);
  }
  m_scene = std::make_unique<Scene>(m_assets);
  GameContext context = CreateContext();
  m_scene->Initialize(context, sceneKey);
  m_assets.CollectUnused();
}

void zorynth::Game::CloseWhenQuitRequested() {
  if (m_sceneLoader.IsQuitRequested()) {
    m_window.close();
  }
}

void zorynth::Game::ApplyPendingSceneLoad() {
  if (m_sceneLoader.HasPendingLoad()) {
    LoadScene(m_sceneLoader.TakePendingLoad());
  }
}

void zorynth::Game::LoadSharedSources() {
  static_assert(catalog::DataSourceAssets.size() <= MaxSharedSourceAssets,
                "too many shared data source assets");
  const int count = static_cast<int>(catalog::DataSourceAssets.size());
  for (int index = 0; index < count; index++) {
    m_sharedSources[index] = m_assets.Load(
        catalog::DataSourceAssets[static_cast<std::size_t>(index)]->GetKey());
  }
}

void zorynth::Game::CleanUp() {
  GameContext context = CreateContext();
  m_scene->CleanUp(context);
  m_scene.reset();
  m_assets.CollectUnused();
}

#ifdef ZORYNTH_DEBUG
void zorynth::Game::ToggleUIDemo() {
  if (m_uiDemo.IsValid() && !m_uiDemo.Get().IsCloseRequested()) {
    m_uiDemo.Get().Close();
    return;
  }
  m_uiDemo = m_scene->GetUI().PushScreen(
      *m_assets.Load(catalog::ScreensUiDemoUI.GetKey()), m_assets);
}
#endif

zorynth::GameContext zorynth::Game::CreateContext() {
  const sf::Time elapsed = m_timeScaler.Scale(m_frameClock.restart());
  return CreateWorldContext(elapsed, m_scene->GetWorld(), m_inputManager,
                            m_assets, m_dataSources, m_sceneLoader,
                            m_timeScaler, m_sounds, m_music);
}
