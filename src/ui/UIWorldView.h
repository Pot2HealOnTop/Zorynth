#ifndef __UI_WORLD_VIEW
#define __UI_WORLD_VIEW

#include "ui/UIElement.h"
#include <SFML/Graphics/RenderTexture.hpp>
#include <memory>

namespace zorynth {
class World;

class UIWorldView : public UIElement {
public:
  UIWorldView();
  ~UIWorldView() override;

  World &GetWorld();

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void OnRenderOffscreen() override;
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  std::unique_ptr<World> m_world;
  sf::RenderTexture m_texture;
  bool m_hasRendered = false;
};
} // namespace zorynth

#endif // __UI_WORLD_VIEW
