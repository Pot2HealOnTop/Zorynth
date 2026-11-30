#ifndef __RENDER_MANAGER
#define __RENDER_MANAGER

#include "core/Handle.h"
#include <cstddef>

namespace sf {
class RenderTarget;
}

namespace zorynth {
class RenderableComponent;

class RenderManager {
public:
  static constexpr std::size_t MaxRenderables = 1024;

  RenderManager() = default;
  RenderManager(const RenderManager &) = delete;
  RenderManager(RenderManager &&) = delete;
  RenderManager &operator=(const RenderManager &) = delete;
  RenderManager &operator=(RenderManager &&) = delete;
  ~RenderManager() = default;

  void Register(Handle<RenderableComponent> renderable);
  void Unregister(Handle<const RenderableComponent> renderable);
  void Render(sf::RenderTarget &target);

  std::size_t GetCount() const { return m_count; }

private:
  void RemoveAt(std::size_t index);
  bool Refresh();
  void Sort();

  Handle<RenderableComponent> m_renderables[MaxRenderables]{};
  std::size_t m_count = 0;
};
} // namespace zorynth

#endif // __RENDER_MANAGER
