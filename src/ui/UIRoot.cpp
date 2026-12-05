#include "ui/UIRoot.h"
#include "core/Fatal.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/View.hpp>

namespace {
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
  RefreshScreenUpdates();
  m_root->Update(context);
  m_root->UpdateLayout(
      sf::FloatRect({0.f, 0.f}, sf::Vector2f(m_referenceSize)));
  RefreshFocus();
}

void zorynth::UIRoot::Render(sf::RenderTarget &target) {
  const sf::View previousView = target.getView();
  target.setView(CreateView(target.getSize()));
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
  m_screenCount--;
  const Handle<UIScreen> screen = m_screens[m_screenCount];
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

sf::Vector2f
zorynth::UIRoot::MapWindowToUI(sf::Vector2i windowPixel,
                               const sf::RenderTarget &target) const {
  return target.mapPixelToCoords(windowPixel, CreateView(target.getSize()));
}
