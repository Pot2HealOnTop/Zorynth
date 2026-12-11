#include "ui/UIRoot.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "core/SceneLoader.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/View.hpp>
#include <cmath>

namespace {
constexpr float LateralDistancePenalty = 2.f;

struct RootTable {
  zorynth::UIRoot *Roots[zorynth::UIRoot::MaxRoots]{};
  int Count = 0;
};

RootTable &GetRootTable() {
  static RootTable table;
  return table;
}
} // namespace

zorynth::UIRoot::UIRoot()
    : m_root(OwningHandle<UIElement>::Create(m_registry)) {
  RootTable &table = GetRootTable();
  if (table.Count >= MaxRoots) {
    Fatal("UIRoot: too many UI roots");
  }
  table.Roots[table.Count] = this;
  table.Count++;
}

zorynth::UIRoot::~UIRoot() {
  RootTable &table = GetRootTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Roots[index] == this) {
      table.Count--;
      table.Roots[index] = table.Roots[table.Count];
      table.Roots[table.Count] = nullptr;
      return;
    }
  }
}

void zorynth::UIRoot::Initialize(const GameContext &context) {
  m_assets = &context.Assets;
  m_scenes = &context.Scenes;
  m_root->Initialize(context);
}

zorynth::Handle<zorynth::UIScreen>
zorynth::UIRoot::OpenScreen(const UIAsset &layout) {
  if (m_assets == nullptr) {
    Fatal("UIRoot::OpenScreen: the UI root is not initialized");
  }
  return PushScreen(layout, *m_assets);
}

void zorynth::UIRoot::QuitGame() {
  if (m_scenes == nullptr) {
    Fatal("UIRoot::QuitGame: the UI root is not initialized");
  }
  m_scenes->RequestQuit();
}

void zorynth::UIRoot::LoadScene(AssetKey<SceneAsset> scene) {
  if (m_scenes == nullptr) {
    Fatal("UIRoot::LoadScene: the UI root is not initialized");
  }
  m_scenes->RequestLoad(scene);
}

zorynth::UIRoot *zorynth::UIRoot::FindOwner(const UIElement &element) {
  const UIElement *top = &element;
  while (top->GetParent().IsValid()) {
    top = &top->GetParent().Get();
  }
  const RootTable &table = GetRootTable();
  for (int index = 0; index < table.Count; index++) {
    if (&table.Roots[index]->m_root.Get() == top) {
      return table.Roots[index];
    }
  }
  return nullptr;
}

void zorynth::UIRoot::Update(const GameContext &context) {
  RemoveClosedScreens();
  RefreshScreenUpdates();
  const bool wasKeyboardCaptured = IsKeyboardCaptured();
  m_root->Update(context);
  m_root->MeasureLayout();
  m_root->UpdateLayout(
      sf::FloatRect({0.f, 0.f}, ComputeVirtualSize(m_targetSize)));
  RefreshFocus();
  RefreshActionMap(context.Input.GetUIActionMap());
  if (wasKeyboardCaptured || IsKeyboardCaptured()) {
    m_previousNavigation = context.Input.GetUIActionMap().Navigate.GetValue();
  } else {
    HandleKeyboard(context.Input.GetUIActionMap());
  }
  HandleMouse(context.Input.GetUIActionMap());
}

void zorynth::UIRoot::RenderOffscreen() { m_root->RenderOffscreen(); }

void zorynth::UIRoot::Render(sf::RenderTarget &target) {
  m_targetSize = target.getSize();
  const sf::View previousView = target.getView();
  target.setView(CreateView(m_targetSize));
  target.draw(*m_root);
  target.setView(previousView);
}

void zorynth::UIRoot::CleanUp(const GameContext &context) {
  SetFocus({});
  m_root->CleanUp(context);
}

void zorynth::UIRoot::ApplyLayout(UIScreen &screen, const UIAsset &layout,
                                  AssetManager &assets) {
  layout.ApplyTo(screen, assets);
}

void zorynth::UIRoot::PopScreen() {
  if (m_screenCount == 0) {
    Fatal("UIRoot::PopScreen: screen stack is empty");
  }
  RemoveScreenAt(m_screenCount - 1);
}

void zorynth::UIRoot::RemoveClosedScreens() {
  for (std::size_t index = m_screenCount; index > 0; index--) {
    const Handle<UIScreen> &screen = m_screens[index - 1];
    if (screen.IsValid() && screen.Get().IsCloseRequested()) {
      RemoveScreenAt(index - 1);
    }
  }
}

void zorynth::UIRoot::RemoveScreenAt(std::size_t index) {
  const Handle<UIScreen> screen = m_screens[index];
  for (std::size_t next = index + 1; next < m_screenCount; next++) {
    m_screens[next - 1] = m_screens[next];
  }
  m_screenCount--;
  m_screens[m_screenCount].Reset();
  if (!screen.IsValid()) {
    return;
  }
  screen.Get().SetUpdateEnabled(false);
  screen.Get().SetVisible(false);
  m_root->RemoveChild(screen);
}

zorynth::Handle<zorynth::UIScreen> zorynth::UIRoot::GetTopScreen() {
  if (m_screenCount == 0) {
    return {};
  }
  return m_screens[m_screenCount - 1];
}

void zorynth::UIRoot::RefreshScreenUpdates() {
  const std::size_t firstUpdatedScreen = FindFirstUpdatedScreen();
  for (std::size_t index = 0; index < m_screenCount; index++) {
    if (m_screens[index].IsValid()) {
      m_screens[index].Get().SetUpdateEnabled(index >= firstUpdatedScreen);
    }
  }
}

std::size_t zorynth::UIRoot::FindFirstUpdatedScreen() const {
  for (std::size_t index = m_screenCount; index > 0; index--) {
    const Handle<UIScreen> &screen = m_screens[index - 1];
    if (screen.IsValid() && screen.Get().IsModal()) {
      return index - 1;
    }
  }
  return 0;
}

void zorynth::UIRoot::Navigate(sf::Vector2f direction) {
  if (direction == sf::Vector2f()) {
    return;
  }
  RefreshFocus();
  if (!m_focus.IsValid()) {
    return;
  }
  const Handle<UIElement> next = FindFocusableToward(direction.normalized());
  if (next.IsValid()) {
    SetFocus(next);
  }
}

void zorynth::UIRoot::Submit() {
  RefreshFocus();
  if (m_focus.IsValid()) {
    m_focus.Get().OnSubmit();
  }
}

void zorynth::UIRoot::Cancel() {
  const Handle<UIScreen> topScreen = GetTopScreen();
  if (topScreen.IsValid()) {
    topScreen.Get().Cancel();
  }
}

void zorynth::UIRoot::PointAt(sf::Vector2f point) {
  RefreshFocus();
  const Handle<UIElement> hovered = FindFocusableAt(point);
  if (hovered.IsValid()) {
    SetFocus(hovered);
  }
}

void zorynth::UIRoot::ClickAt(sf::Vector2f point) {
  RefreshFocus();
  const Handle<UIElement> clicked = FindFocusableAt(point);
  if (clicked.IsValid()) {
    SetFocus(clicked);
    clicked.Get().OnSubmit();
  }
}

void zorynth::UIRoot::ContextClickAt(sf::Vector2f point) {
  RefreshFocus();
  Handle<UIElement> clicked = FindFocusableAt(point);
  if (clicked.IsValid()) {
    SetFocus(clicked);
  } else {
    clicked = FindDeepestAt(point);
  }
  if (!clicked.IsValid()) {
    return;
  }
  UIElement *receiver = &clicked.Get();
  while (receiver != nullptr &&
         !receiver->OnContextClick(clicked.Get(), point)) {
    const Handle<UIElement> parent = receiver->GetParent();
    receiver = parent.IsValid() ? &parent.Get() : nullptr;
  }
}

void zorynth::UIRoot::RefreshFocus() {
  CollectFocusables();
  if (IsCollectedFocusable(m_focus)) {
    return;
  }
  SetFocus(m_focusableCount > 0 ? m_focusables[0] : Handle<UIElement>());
}

void zorynth::UIRoot::SetFocus(Handle<UIElement> element) {
  if (element == m_focus) {
    return;
  }
  if (m_focus.IsValid()) {
    m_focus.Get().SetFocused(false);
  }
  m_focus = element;
  if (m_focus.IsValid()) {
    m_focus.Get().SetFocused(true);
  }
}

void zorynth::UIRoot::CollectFocusables() {
  for (std::size_t index = 0; index < m_focusableCount; index++) {
    m_focusables[index].Reset();
  }
  m_focusableCount = 0;
  const Handle<UIScreen> topScreen = GetTopScreen();
  if (topScreen.IsValid()) {
    AddFocusables(topScreen.Get());
  }
}

void zorynth::UIRoot::AddFocusables(UIElement &element) {
  if (!element.IsVisible() || !element.IsInteractive()) {
    return;
  }
  if (element.IsFocusable()) {
    if (m_focusableCount >= MaxFocusables) {
      Fatal("UIRoot::AddFocusables: focusable capacity exceeded");
    }
    m_focusables[m_focusableCount] = HandleOf(element);
    m_focusableCount++;
  }
  for (std::size_t index = 0; index < element.GetChildCount(); index++) {
    AddFocusables(element.GetChild(index).Get());
  }
}

bool zorynth::UIRoot::IsCollectedFocusable(
    Handle<const UIElement> element) const {
  if (!element.IsValid()) {
    return false;
  }
  for (std::size_t index = 0; index < m_focusableCount; index++) {
    if (m_focusables[index] == element) {
      return true;
    }
  }
  return false;
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIRoot::FindFocusableToward(sf::Vector2f direction) const {
  const sf::Vector2f origin = m_focus.Get().GetRect().getCenter();
  Handle<UIElement> best;
  float bestScore = 0.f;
  for (std::size_t index = 0; index < m_focusableCount; index++) {
    const Handle<UIElement> &candidate = m_focusables[index];
    const sf::Vector2f offset = candidate.Get().GetRect().getCenter() - origin;
    if (candidate == m_focus || offset.dot(direction) <= 0.f) {
      continue;
    }
    const float score = offset.length() + LateralDistancePenalty *
                                              std::abs(offset.cross(direction));
    if (!best.IsValid() || score < bestScore) {
      best = candidate;
      bestScore = score;
    }
  }
  return best;
}

void zorynth::UIRoot::RefreshActionMap(action::UI &actions) const {
  if (m_focusableCount > 0) {
    actions.Enable();
  } else {
    actions.Disable();
  }
}

bool zorynth::UIRoot::IsKeyboardCaptured() const {
  return m_focus.IsValid() && m_focus.Get().IsCapturingKeyboard();
}

void zorynth::UIRoot::HandleKeyboard(const action::UI &actions) {
  const sf::Vector2f navigation = actions.Navigate.GetValue();
  if (navigation != m_previousNavigation) {
    Navigate(navigation);
  }
  m_previousNavigation = navigation;
  if (actions.Submit.IsPressedThisFrame()) {
    Submit();
  }
  if (actions.Cancel.IsPressedThisFrame()) {
    Cancel();
  }
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIRoot::FindFocusableAt(sf::Vector2f point) const {
  for (std::size_t index = m_focusableCount; index > 0; index--) {
    const Handle<UIElement> &candidate = m_focusables[index - 1];
    if (candidate.Get().GetRect().contains(point) &&
        candidate.Get().IsPointUnclipped(point)) {
      return candidate;
    }
  }
  return {};
}

void zorynth::UIRoot::HandleMouse(const action::UI &actions) {
  const sf::Vector2f point = MapPixelToUI(actions.Pointer.GetValue());
  if (IsPointerCaptured()) {
    if (actions.Click.GetValue()) {
      DragTo(point);
    } else {
      ReleasePointer();
    }
    return;
  }
  if (actions.Pointer.HasMovedThisFrame() && !IsKeyboardCaptured()) {
    PointAt(point);
  }
  if (actions.Click.IsPressedThisFrame() && !PressAt(point)) {
    ClickAt(point);
  }
  if (actions.ContextClick.IsPressedThisFrame()) {
    ContextClickAt(point);
  }
  if (actions.Wheel.GetValue() != 0.f) {
    ScrollAt(point, actions.Wheel.GetValue());
  }
  if (actions.HorizontalWheel.GetValue() != 0.f) {
    ScrollHorizontallyAt(point, actions.HorizontalWheel.GetValue());
  }
}

void zorynth::UIRoot::ScrollAt(sf::Vector2f point, float delta) {
  const Handle<UIScreen> topScreen = GetTopScreen();
  if (topScreen.IsValid()) {
    ScrollWithin(topScreen.Get(), point, delta, false);
  }
}

void zorynth::UIRoot::ScrollHorizontallyAt(sf::Vector2f point, float delta) {
  const Handle<UIScreen> topScreen = GetTopScreen();
  if (topScreen.IsValid()) {
    ScrollWithin(topScreen.Get(), point, delta, true);
  }
}

bool zorynth::UIRoot::PressAt(sf::Vector2f point) {
  ReleasePointer();
  const Handle<UIScreen> topScreen = GetTopScreen();
  if (topScreen.IsValid()) {
    m_pointerCapture = PressWithin(topScreen.Get(), point);
  }
  return IsPointerCaptured();
}

void zorynth::UIRoot::DragTo(sf::Vector2f point) {
  if (IsPointerCaptured()) {
    m_pointerCapture.Get().OnPointerDragged(point);
  }
}

void zorynth::UIRoot::ReleasePointer() {
  if (IsPointerCaptured()) {
    m_pointerCapture.Get().OnPointerReleased();
  }
  m_pointerCapture.Reset();
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIRoot::FindDeepestAt(sf::Vector2f point) {
  const Handle<UIScreen> topScreen = GetTopScreen();
  return topScreen.IsValid() ? FindDeepestWithin(topScreen.Get(), point)
                             : Handle<UIElement>{};
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIRoot::FindDeepestWithin(UIElement &element, sf::Vector2f point) {
  const bool isInside = element.GetRect().contains(point);
  if (!element.IsVisible() || !element.IsInteractive() ||
      (element.IsClippingChildren() && !isInside)) {
    return {};
  }
  for (std::size_t index = element.GetChildCount(); index > 0; index--) {
    const Handle<UIElement> found =
        FindDeepestWithin(element.GetChild(index - 1).Get(), point);
    if (found.IsValid()) {
      return found;
    }
  }
  return isInside ? HandleOf<UIElement>(element) : Handle<UIElement>{};
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIRoot::PressWithin(UIElement &element, sf::Vector2f point) {
  const bool isInside = element.GetRect().contains(point);
  if (!element.IsVisible() || !element.IsInteractive() ||
      (element.IsClippingChildren() && !isInside)) {
    return {};
  }
  for (std::size_t index = element.GetChildCount(); index > 0; index--) {
    const Handle<UIElement> pressed =
        PressWithin(element.GetChild(index - 1).Get(), point);
    if (pressed.IsValid()) {
      return pressed;
    }
  }
  if (isInside && element.OnPointerPressed(point)) {
    return HandleOf<UIElement>(element);
  }
  return {};
}

bool zorynth::UIRoot::ScrollWithin(UIElement &element, sf::Vector2f point,
                                   float delta, bool isHorizontal) {
  const bool isInside = element.GetRect().contains(point);
  if (!element.IsVisible() || !element.IsInteractive() ||
      (element.IsClippingChildren() && !isInside)) {
    return false;
  }
  for (std::size_t index = element.GetChildCount(); index > 0; index--) {
    if (ScrollWithin(element.GetChild(index - 1).Get(), point, delta,
                     isHorizontal)) {
      return true;
    }
  }
  if (!isInside) {
    return false;
  }
  return isHorizontal ? element.OnHorizontalScroll(delta)
                      : element.OnScroll(delta);
}

void zorynth::UIRoot::SetReferenceSize(sf::Vector2u referenceSize) {
  if (referenceSize.x == 0 || referenceSize.y == 0) {
    Fatal("UIRoot::SetReferenceSize: reference size must not be empty");
  }
  m_referenceSize = referenceSize;
}

unsigned zorynth::UIRoot::ComputeScale(sf::Vector2u targetSize) const {
  const unsigned horizontalScale = targetSize.x / m_referenceSize.x;
  const unsigned verticalScale = targetSize.y / m_referenceSize.y;
  const unsigned scale =
      horizontalScale < verticalScale ? horizontalScale : verticalScale;
  return scale > 0 ? scale : 1;
}

sf::View zorynth::UIRoot::CreateView(sf::Vector2u targetSize) const {
  if (targetSize.x == 0 || targetSize.y == 0) {
    Fatal("UIRoot::CreateView: target size must not be empty");
  }
  return sf::View(sf::FloatRect({0.f, 0.f}, ComputeVirtualSize(targetSize)));
}

sf::Vector2f
zorynth::UIRoot::ComputeVirtualSize(sf::Vector2u targetSize) const {
  return sf::Vector2f(targetSize) /
         static_cast<float>(ComputeScale(targetSize));
}

sf::Vector2f zorynth::UIRoot::MapPixelToUI(sf::Vector2i targetPixel) const {
  return sf::Vector2f(targetPixel) /
         static_cast<float>(ComputeScale(m_targetSize));
}
