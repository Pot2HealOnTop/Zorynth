#include "core/Game.h"
#include "assets/DataSourcesAsset.h"
#include "assets/UIAsset.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <cstddef>

zorynth::Game::Game() : 
m_window(),
m_frameClock(), 
m_inputManager(),
m_assets(),
m_dataSources(),
m_scene(m_assets) {}

zorynth::Game::~Game() {}

void zorynth::Game::Initialize() {
  m_window.create(sf::VideoMode({800, 800}), "Zorynth");
  m_assets.RegisterCatalog();
  LoadSharedSources();
  m_frameClock.restart();
  GameContext context = CreateContext();
  m_scene.Initialize(context);
  m_ui.Initialize(context);
  m_ui.PushScreen(*m_assets.Load(catalog::ScreensHudUI.GetKey()), m_assets);
}

void zorynth::Game::Update() {
  while (m_window.isOpen()) {
    GameContext context = CreateContext();
    while (const std::optional event = m_window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        m_window.close();
      }
    }

    m_inputManager.Update(m_window);
#ifdef ZORYNTH_DEBUG
    if (m_inputManager.GetDebugActionMap().ToggleUIDemo.IsPressedThisFrame()) {
      ToggleUIDemo();
    }
#endif
    m_ui.Update(context);
    m_scene.Update(context);
    m_dataSources.CollectUnused();

    m_window.clear();
    m_scene.Render(m_window);
    m_ui.Render(m_window);
    m_window.display();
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
  m_ui.CleanUp(context);
  m_scene.CleanUp(context);
  m_assets.CollectUnused();
}

#ifdef ZORYNTH_DEBUG
void zorynth::Game::ToggleUIDemo() {
  if (m_uiDemo.IsValid() && !m_uiDemo.Get().IsCloseRequested()) {
    m_uiDemo.Get().Close();
    return;
  }
  m_uiDemo = m_ui.PushScreen<UIDemoScreen>(
      *m_assets.Load(catalog::ScreensUiDemoUI.GetKey()), m_assets);
}
#endif

zorynth::GameContext zorynth::Game::CreateContext() {
  return GameContext{m_frameClock.restart(), m_scene.GetRenderer(),
                     m_inputManager, m_scene.GetPhysics(),
                     m_scene.GetCameras(), m_assets, m_dataSources};
}
