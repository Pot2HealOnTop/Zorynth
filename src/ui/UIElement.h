#ifndef __UI_ELEMENT
#define __UI_ELEMENT

#include "core/Fatal.h"
#include "core/Handle.h"
#include "core/ZObject.h"
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace sf {
class RenderTarget;
}

namespace zorynth {
class FieldVisitor;
struct GameContext;

class UIElement : public ZObject, public sf::Drawable {
public:
  static constexpr std::size_t MaxChildren = 32;

  UIElement() = default;
  ~UIElement() override = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void CleanUp(const GameContext &context);

  virtual void Describe(FieldVisitor &visitor);

  template <typename T> Handle<T> AddChild() {
    static_assert(std::is_base_of_v<UIElement, T>,
                  "T must derive from zorynth::UIElement");
    if (GetRegistry() == nullptr) {
      Fatal("UIElement::AddChild: element is not registered");
    }
    if (m_childCount >= MaxChildren) {
      Fatal("UIElement::AddChild: child capacity exceeded");
    }
    OwningHandle<T> child = OwningHandle<T>::Create(*GetRegistry());
    const Handle<T> handle = child.GetHandle();
    child->m_parent = HandleOf<UIElement>(*this);
    m_children[m_childCount] = std::move(child);
    m_childCount++;
    return handle;
  }

  void RemoveChild(Handle<UIElement> child);
  void Destroy();

  Handle<UIElement> GetParent() { return m_parent; }
  Handle<const UIElement> GetParent() const { return m_parent; }
  std::size_t GetChildCount() const { return m_childCount; }
  Handle<UIElement> GetChild(std::size_t index);
  Handle<const UIElement> GetChild(std::size_t index) const;

  void SetVisible(bool isVisible) { m_isVisible = isVisible; }
  bool IsVisible() const { return m_isVisible; }
  bool IsInitialized() const { return m_isInitialized; }

protected:
  virtual void OnInitialize(const GameContext &) {}
  virtual void OnUpdate(const GameContext &) {}
  virtual void OnCleanUp(const GameContext &) {}
  virtual void DrawSelf(sf::RenderTarget &, sf::RenderStates) const {}

private:
  void draw(sf::RenderTarget &target, sf::RenderStates states) const final;
  void FlushRemove(const GameContext &context);
  std::size_t FindChildIndex(Handle<const UIElement> child) const;
  bool IsPendingRemove(Handle<const UIElement> child) const;

  Handle<UIElement> m_parent;
  OwningHandle<UIElement> m_children[MaxChildren]{};
  std::size_t m_childCount = 0;
  Handle<UIElement> m_pendingRemove[MaxChildren]{};
  std::size_t m_pendingRemoveCount = 0;
  bool m_isVisible = true;
  bool m_isInitialized = false;
};
} // namespace zorynth

#endif // __UI_ELEMENT
