#ifndef __SCENE
#define __SCENE

#include "World.h"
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
  World m_world{};
};
} // namespace zorynth

#endif // __SCENE
