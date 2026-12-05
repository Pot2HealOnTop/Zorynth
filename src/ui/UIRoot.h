#ifndef __UI_ROOT
#define __UI_ROOT

#include "core/Handle.h"
#include "core/ZObjectRegistry.h"
#include "ui/UIElement.h"
#include <SFML/System/Vector2.hpp>

namespace sf {
class RenderTarget;
class View;
} // namespace sf

namespace zorynth {
struct GameContext;

class UIRoot {
public:
  static constexpr sf::Vector2u DefaultReferenceSize{800, 800};

  UIRoot();
  UIRoot(const UIRoot &) = delete;
  UIRoot(UIRoot &&) = delete;
  UIRoot &operator=(const UIRoot &) = delete;
  UIRoot &operator=(UIRoot &&) = delete;
  ~UIRoot() = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void Render(sf::RenderTarget &target);
  void CleanUp(const GameContext &context);

  void SetReferenceSize(sf::Vector2u referenceSize);
  sf::Vector2u GetReferenceSize() const { return m_referenceSize; }

  unsigned ComputeScale(sf::Vector2u targetSize) const;
  sf::View CreateView(sf::Vector2u targetSize) const;
  sf::Vector2f MapWindowToUI(sf::Vector2i windowPixel,
                             const sf::RenderTarget &target) const;

  Handle<UIElement> GetRoot() { return m_root.GetHandle(); }
  Handle<const UIElement> GetRoot() const { return m_root.GetHandle(); }

private:
  ZObjectRegistry m_registry{};
  OwningHandle<UIElement> m_root;
  sf::Vector2u m_referenceSize = DefaultReferenceSize;
};
} // namespace zorynth

#endif // __UI_ROOT
