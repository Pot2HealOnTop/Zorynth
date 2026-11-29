#include "core/Game.h"
int main() {
  static zorynth::Game game;
  game.Initialize();
  game.Update();
  game.CleanUp();
}
