#ifndef __UI_WORLD_VIEW
#define __UI_WORLD_VIEW

#include "ui/UIElement.h"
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
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  std::unique_ptr<World> m_world;
};
} // namespace zorynth

#endif // __UI_WORLD_VIEW
