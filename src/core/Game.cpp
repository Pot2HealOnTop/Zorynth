#include "Game.h"
#include <SFML/Graphics/RenderWindow.hpp>

zorynth::Game::Game() : m_window(), m_frameClock(), m_inputManager() {}
zorynth::Game::~Game() {}

void zorynth::Game::Initialize() {
  m_window = sf::RenderWindow(sf::VideoMode({200, 200}), "Zorynth");
  m_frameClock = sf::Clock();
}

void zorynth::Game::Update() {
  while (m_window.isOpen()) {
    sf::Time elapseTime = m_frameClock.restart();
    while (const std::optional event = m_window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        m_window.close();
      }
      m_inputManager.HandleEvent(*event);
    }

    m_window.clear();
    m_window.display();
  }
}

void zorynth::Game::CleanUp() {}
