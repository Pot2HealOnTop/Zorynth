#ifndef __UI_ROOT
#define __UI_ROOT

#include "assets/AssetKey.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "core/ZObjectRegistry.h"
#include "ui/UIElement.h"
#include "ui/UIScreen.h"
#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <type_traits>

namespace sf {
class RenderTarget;
class View;
} // namespace sf

namespace zorynth {
class AssetManager;
class SceneAsset;
class SceneLoader;
class UIAsset;
struct GameContext;

namespace action {
class UI;
}

class UIRoot {
public:
  static constexpr sf::Vector2u DefaultReferenceSize{800, 800};
  static constexpr std::size_t MaxScreens = 8;
  static constexpr std::size_t MaxFocusables = 512;
  static constexpr int MaxRoots = 8;

  UIRoot();
  UIRoot(const UIRoot &) = delete;
  UIRoot(UIRoot &&) = delete;
  UIRoot &operator=(const UIRoot &) = delete;
  UIRoot &operator=(UIRoot &&) = delete;
  ~UIRoot();

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void RenderOffscreen();
  void Render(sf::RenderTarget &target);
  void CleanUp(const GameContext &context);

  void SetReferenceSize(sf::Vector2u referenceSize);
  sf::Vector2u GetReferenceSize() const { return m_referenceSize; }

  unsigned ComputeScale(sf::Vector2u targetSize) const;
  sf::Vector2f ComputeVirtualSize(sf::Vector2u targetSize) const;
  sf::View CreateView(sf::Vector2u targetSize) const;
  sf::Vector2f MapPixelToUI(sf::Vector2i targetPixel) const;

  Handle<UIElement> GetRoot() { return m_root.GetHandle(); }
  Handle<const UIElement> GetRoot() const { return m_root.GetHandle(); }

  template <typename T> Handle<T> PushScreen() {
    static_assert(std::is_base_of_v<UIScreen, T>,
                  "T must derive from zorynth::UIScreen");
    if (m_screenCount >= MaxScreens) {
      Fatal("UIRoot::PushScreen: screen capacity exceeded");
    }
    const Handle<T> screen = m_root->AddChild<T>();
    m_screens[m_screenCount] = screen;
    m_screenCount++;
    return screen;
  }

  template <typename T = UIScreen>
  Handle<T> PushScreen(const UIAsset &layout, AssetManager &assets) {
    const Handle<T> screen = PushScreen<T>();
    ApplyLayout(screen.Get(), layout, assets);
    return screen;
  }

  Handle<UIScreen> OpenScreen(const UIAsset &layout);
  void LoadScene(AssetKey<SceneAsset> scene);
  void QuitGame();
  static UIRoot *FindOwner(const UIElement &element);

  void PopScreen();
  Handle<UIScreen> GetTopScreen();
  std::size_t GetScreenCount() const { return m_screenCount; }

  Handle<UIElement> GetFocus() const { return m_focus; }
  void Navigate(sf::Vector2f direction);
  void Submit();
  void Cancel();
  void PointAt(sf::Vector2f point);
  void ContextClickAt(sf::Vector2f point);
  void ClickAt(sf::Vector2f point);
  void ScrollAt(sf::Vector2f point, float delta);
  void ScrollHorizontallyAt(sf::Vector2f point, float delta);
  bool PressAt(sf::Vector2f point);
  void DragTo(sf::Vector2f point);
  void ReleasePointer();
  bool IsPointerCaptured() const { return m_pointerCapture.IsValid(); }

private:
  static void ApplyLayout(UIScreen &screen, const UIAsset &layout,
                          AssetManager &assets);
  void RemoveClosedScreens();
  void RemoveScreenAt(std::size_t index);
  void RefreshScreenUpdates();
  std::size_t FindFirstUpdatedScreen() const;
  void RefreshFocus();
  void SetFocus(Handle<UIElement> element);
  void CollectFocusables();
  void AddFocusables(UIElement &element);
  bool IsCollectedFocusable(Handle<const UIElement> element) const;
  Handle<UIElement> FindFocusableToward(sf::Vector2f direction) const;
  void RefreshActionMap(action::UI &actions) const;
  bool IsKeyboardCaptured() const;
  void HandleKeyboard(const action::UI &actions);
  Handle<UIElement> FindFocusableAt(sf::Vector2f point) const;
  Handle<UIElement> FindDeepestAt(sf::Vector2f point);
  static Handle<UIElement> FindDeepestWithin(UIElement &element,
                                             sf::Vector2f point);
  void HandleMouse(const action::UI &actions);
  bool ScrollWithin(UIElement &element, sf::Vector2f point, float delta,
                    bool isHorizontal);
  Handle<UIElement> PressWithin(UIElement &element, sf::Vector2f point);

  ZObjectRegistry m_registry{};
  OwningHandle<UIElement> m_root;
  sf::Vector2u m_referenceSize = DefaultReferenceSize;
  Handle<UIScreen> m_screens[MaxScreens]{};
  std::size_t m_screenCount = 0;
  Handle<UIElement> m_focus;
  Handle<UIElement> m_pointerCapture;
  Handle<UIElement> m_focusables[MaxFocusables]{};
  std::size_t m_focusableCount = 0;
  sf::Vector2f m_previousNavigation{};
  sf::Vector2u m_targetSize = DefaultReferenceSize;
  AssetManager *m_assets = nullptr;
  SceneLoader *m_scenes = nullptr;
};
} // namespace zorynth

#endif // __UI_ROOT
