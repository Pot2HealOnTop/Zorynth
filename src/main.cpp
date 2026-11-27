#include "core/Game.h"
int main() {
  zorynth::Game game = zorynth::Game();
  game.Initialize();
  game.Update();
  game.CleanUp();
}
