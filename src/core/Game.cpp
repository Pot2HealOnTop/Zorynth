#include "Game.h"
#include "Component.h"
#include "GameContext.h"
#include <SFML/Graphics/RenderWindow.hpp>

zorynth::Game::Game() : m_window(), m_frameClock() {
  m_activeScene = m_scenes.emplace_back(std::make_unique<Scene>()).get();
}
zorynth::Game::~Game() {}

void zorynth::Game::Initialize() {
  m_window = sf::RenderWindow(sf::VideoMode({200, 200}), "Zorynth");
  m_frameClock = sf::Clock();
  GameContext context = CreateContext();
  if (m_activeScene != nullptr) {
    m_activeScene->Initialize(context);
  }
}

void zorynth::Game::Update() {
  while (m_window.isOpen()) {
    GameContext context = CreateContext();
    while (const std::optional event = m_window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        m_window.close();
      }
    }

    if (m_activeScene != nullptr) {
      m_activeScene->Update(context);
    }

    m_window.clear();
    m_window.display();
  }
}

void zorynth::Game::CleanUp() {
  GameContext context = CreateContext();
  if (m_activeScene != nullptr) {
    m_activeScene->CleanUp(context);
  }
}

zorynth::GameContext zorynth::Game::CreateContext() {
  GameContext context = GameContext();
  context.ElapsedTime = m_frameClock.restart();

  return context;
}
