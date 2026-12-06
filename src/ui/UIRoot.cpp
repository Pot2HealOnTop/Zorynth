#include "ui/UIRoot.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/View.hpp>
#include <cmath>

namespace {
constexpr float LateralDistancePenalty = 2.f;

float ComputeCenteredOffset(unsigned targetLength, unsigned contentLength) {
  const int offset =
      (static_cast<int>(targetLength) - static_cast<int>(contentLength)) / 2;
  return static_cast<float>(offset) / static_cast<float>(targetLength);
}

float ComputeRatio(unsigned contentLength, unsigned targetLength) {
  return static_cast<float>(contentLength) / static_cast<float>(targetLength);
}
} // namespace

zorynth::UIRoot::UIRoot()
    : m_root(OwningHandle<UIElement>::Create(m_registry)) {}

void zorynth::UIRoot::Initialize(const GameContext &context) {
  m_root->Initialize(context);
}

void zorynth::UIRoot::Update(const GameContext &context) {
  RemoveClosedScreens();
  RefreshScreenUpdates();
  m_root->Update(context);
  m_root->UpdateLayout(
      sf::FloatRect({0.f, 0.f}, sf::Vector2f(m_referenceSize)));
  RefreshFocus();
  RefreshActionMap(context.Input.GetUIActionMap());
  HandleKeyboard(context.Input.GetUIActionMap());
  HandleMouse(context.Input.GetUIActionMap());
}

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
    topScreen.Get().OnCancel();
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
  if (!element.IsVisible()) {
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
    if (candidate.Get().GetRect().contains(point)) {
      return candidate;
    }
  }
  return {};
}

void zorynth::UIRoot::HandleMouse(const action::UI &actions) {
  const sf::Vector2f point = MapPixelToUI(actions.Pointer.GetValue());
  if (actions.Pointer.HasMovedThisFrame()) {
    PointAt(point);
  }
  if (actions.Click.IsPressedThisFrame()) {
    ClickAt(point);
  }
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
  const sf::Vector2u scaledSize = m_referenceSize * ComputeScale(targetSize);
  sf::View view(sf::FloatRect({0.f, 0.f}, sf::Vector2f(m_referenceSize)));
  view.setViewport(
      sf::FloatRect({ComputeCenteredOffset(targetSize.x, scaledSize.x),
                     ComputeCenteredOffset(targetSize.y, scaledSize.y)},
                    {ComputeRatio(scaledSize.x, targetSize.x),
                     ComputeRatio(scaledSize.y, targetSize.y)}));
  return view;
}

sf::Vector2f zorynth::UIRoot::MapPixelToUI(sf::Vector2i targetPixel) const {
  const unsigned scale = ComputeScale(m_targetSize);
  const sf::Vector2i scaledSize(m_referenceSize * scale);
  const sf::Vector2i offset = (sf::Vector2i(m_targetSize) - scaledSize) / 2;
  return sf::Vector2f(targetPixel - offset) / static_cast<float>(scale);
}
