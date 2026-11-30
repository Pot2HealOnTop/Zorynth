#ifndef __SCENE
#define __SCENE

#include "core/World.h"
#include <SFML/Graphics/Texture.hpp>

namespace zorynth {
struct GameContext;
class Scene {
public:
  Scene() = default;
  Scene(const Scene &) = delete;
  Scene(Scene &&) = delete;
  Scene &operator=(const Scene &) = delete;
  Scene &operator=(Scene &&) = delete;
  ~Scene() = default;

  void Initialize(GameContext &context);
  void Update(GameContext &context);
  void Render(sf::RenderTarget &target) const;
  void CleanUp(GameContext &context);

private:
  // Declared before m_world so it is destroyed after the entities using it.
  sf::Texture m_wizardTexture{};
  World m_world{};
};
} // namespace zorynth

#endif // __SCENE
