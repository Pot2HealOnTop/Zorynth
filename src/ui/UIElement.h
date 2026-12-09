#ifndef __UI_ELEMENT
#define __UI_ELEMENT

#include "core/Fatal.h"
#include "core/Handle.h"
#include "core/ZObject.h"
#include "data/BindableValue.h"
#include "data/IDataSourceScope.h"
#include "data/LocalDataSources.h"
#include "ui/UICommandList.h"
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace sf {
class RenderTarget;
}

namespace zorynth {
class FieldVisitor;
struct GameContext;

class UIElement : public ZObject, public sf::Drawable, public IDataSourceScope {
public:
  static constexpr std::size_t MaxChildren = 32;

  UIElement() = default;
  ~UIElement() override = default;

  void Initialize(const GameContext &context);
  void Update(const GameContext &context);
  void RenderOffscreen();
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

  template <typename T> Handle<T> FindChild(std::string_view name) {
    const Handle<UIElement> found = FindDescendant(name);
    if (!found.IsValid()) {
      return {};
    }
    const Handle<T> child = found.Cast<T>();
    if (!child.IsValid()) {
      Fatal("UIElement::FindChild: element '" + std::string(name) +
            "' has another type");
    }
    return child;
  }

  void RemoveChild(Handle<UIElement> child);
  void Destroy();

  Handle<UIElement> GetParent() { return m_parent; }
  Handle<const UIElement> GetParent() const { return m_parent; }
  std::size_t GetChildCount() const { return m_childCount; }
  Handle<UIElement> GetChild(std::size_t index);
  Handle<const UIElement> GetChild(std::size_t index) const;

  LocalDataSources &GetLocalSources();
  const LocalDataSources *FindLocalSources() const {
    return m_localSources.get();
  }
  void PassSource(std::string_view name, DataSourceBase &source);
  void PassSource(std::string_view name, DataSourceAccess access);
  void PassSourceByName(std::string_view name, std::string_view sourceName);
  DataSourceTypeId FindLocalType(std::string_view name) const override;
  DataSourceBase *FindLocalSource(std::string_view name) const override;
  bool IsLocalWritable(std::string_view name) const override;

  void SetName(std::string_view name) { m_name = name; }
  const std::string &GetName() const { return m_name; }
  void MarkAsAssetRoot() { m_isAssetRoot = true; }
  bool IsAssetRoot() const { return m_isAssetRoot; }
  UIElement &FindAssetRoot();

  void SetAnchors(sf::Vector2f anchorMin, sf::Vector2f anchorMax);
  sf::Vector2f GetAnchorMin() const { return m_anchorMin; }
  sf::Vector2f GetAnchorMax() const { return m_anchorMax; }

  void SetPivot(sf::Vector2f pivot) { m_pivot = pivot; }
  sf::Vector2f GetPivot() const { return m_pivot; }

  virtual float MeasureContentWidth() const;
  void SetPosition(sf::Vector2f position) { m_position = position; }
  sf::Vector2f GetPosition() const { return m_position; }

  void SetSize(sf::Vector2f size) { m_size = size; }
  sf::Vector2f GetSize() const { return m_size; }

  void SetMinSize(sf::Vector2f minSize);
  sf::Vector2f GetMinSize() const { return m_minSize; }

  void SetMaxSize(sf::Vector2f maxSize);
  sf::Vector2f GetMaxSize() const { return m_maxSize; }

  void SetFittingContent(bool isFittingContent) {
    m_isFittingContent = isFittingContent;
  }
  bool IsFittingContent() const { return m_isFittingContent; }

  void SetFlex(float flex);
  float GetFlex() const { return m_flex; }

  void MeasureLayout();
  sf::Vector2f GetMeasuredMinSize() const { return m_measuredMinSize; }
  sf::Vector2f ApplySizeConstraints(sf::Vector2f size) const;

  void UpdateLayout(sf::FloatRect parentRect);
  sf::FloatRect GetRect() const { return m_rect; }

  void SetVisible(bool isVisible) { m_isVisible = isVisible; }
  bool IsVisible() const { return m_isVisible; }
  bool IsVisibleInHierarchy() const;

  void SetClippingChildren(bool isClippingChildren) {
    m_isClippingChildren = isClippingChildren;
  }
  bool IsClippingChildren() const { return m_isClippingChildren; }
  bool IsPointUnclipped(sf::Vector2f point) const;

  void SetUpdateEnabled(bool isUpdateEnabled) {
    m_isUpdateEnabled = isUpdateEnabled;
  }
  bool IsUpdateEnabled() const { return m_isUpdateEnabled; }

  bool IsInitialized() const { return m_isInitialized; }

  void SetFocusable(bool isFocusable) { m_isFocusable = isFocusable; }
  bool IsFocusable() const { return m_isFocusable; }
  bool IsFocused() const { return m_isFocused; }
  virtual bool IsCapturingKeyboard() const { return false; }
  bool HasDescendantCapturingKeyboard() const;

  void SetInteractive(bool isInteractive) { m_isInteractive = isInteractive; }
  bool IsInteractive() const { return m_isInteractive; }

  void SetEditTime(bool isEditTime) { m_isEditTime = isEditTime; }
  bool IsEditTime() const override;

protected:
  static void DrawClipped(sf::RenderTarget &target, sf::RenderStates states,
                          sf::FloatRect clipRect, const sf::Drawable &drawable);
  virtual void OnInitialize(const GameContext &) {}
  virtual void OnUpdate(const GameContext &) {}
  virtual void OnRenderOffscreen() {}
  virtual void OnCleanUp(const GameContext &) {}
  virtual void DrawSelf(sf::RenderTarget &, sf::RenderStates) const {}
  sf::Vector2f ComputeMinSize() const;
  virtual sf::Vector2f ComputeContentSize() const;
  virtual void LayoutChildren();
  void PlaceChild(std::size_t index, sf::FloatRect rect);
  virtual void OnFocusGained() {}
  virtual void OnFocusLost() {}
  virtual void OnSubmit() {}
  virtual bool OnScroll(float) { return false; }
  virtual bool OnHorizontalScroll(float) { return false; }
  virtual bool OnPointerPressed(sf::Vector2f) { return false; }
  virtual void OnPointerDragged(sf::Vector2f) {}
  virtual void OnPointerReleased() {}
  virtual bool OnContextClick(UIElement &, sf::Vector2f) { return false; }
  virtual void DrawOverlay(sf::RenderTarget &, sf::RenderStates) const {}

private:
  static void BindCommands(const std::unique_ptr<UICommandList> &commands,
                           const GameContext &context, UIElement &self);
  static void ExecuteCommands(const std::unique_ptr<UICommandList> &commands);
  static void UnbindCommands(const std::unique_ptr<UICommandList> &commands);
  void CheckPassedSource(std::string_view name) const;

  friend class UIRoot;

  void SetFocused(bool isFocused);
  void draw(sf::RenderTarget &target, sf::RenderStates states) const final;
  void DrawChildren(sf::RenderTarget &target, sf::RenderStates states) const;
  void FlushRemove(const GameContext &context);
  std::size_t FindChildIndex(Handle<const UIElement> child) const;
  Handle<UIElement> FindDescendant(std::string_view name);
  bool IsPendingRemove(Handle<const UIElement> child) const;

  std::string m_name;
  Handle<UIElement> m_parent;
  std::unique_ptr<LocalDataSources> m_localSources;
  std::unique_ptr<UICommandList> m_initCommands;
  std::unique_ptr<UICommandList> m_updateCommands;
  std::unique_ptr<UICommandList> m_cleanUpCommands;
  OwningHandle<UIElement> m_children[MaxChildren]{};
  std::size_t m_childCount = 0;
  Handle<UIElement> m_pendingRemove[MaxChildren]{};
  std::size_t m_pendingRemoveCount = 0;
  sf::Vector2f m_anchorMin{0.f, 0.f};
  sf::Vector2f m_anchorMax{1.f, 1.f};
  sf::Vector2f m_pivot{0.f, 0.f};
  sf::Vector2f m_position{};
  sf::Vector2f m_size{};
  sf::Vector2f m_minSize{};
  sf::Vector2f m_maxSize{};
  sf::Vector2f m_measuredMinSize{};
  float m_flex = 0.f;
  sf::FloatRect m_rect{};
  bool m_isFittingContent = false;
  bool m_isVisible = true;
  BindableValue<bool> m_visibleValue;
  bool m_isClippingChildren = false;
  bool m_isInteractive = true;
  bool m_isEditTime = false;
  bool m_isUpdateEnabled = true;
  bool m_isInitialized = false;
  bool m_isFocusable = false;
  bool m_isFocused = false;
  bool m_isAssetRoot = false;
};
} // namespace zorynth

#endif // __UI_ELEMENT
