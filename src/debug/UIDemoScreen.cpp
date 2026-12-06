#include "debug/UIDemoScreen.h"
#include "assets/AssetManager.h"
#include "core/GameContext.h"
#include "generated/AssetCatalog.h"
#include "ui/UIButton.h"
#include "ui/UIContainer.h"
#include "ui/UIPanel.h"
#include "ui/UIProgressBar.h"
#include "ui/UIText.h"
#include <SFML/Graphics/Color.hpp>

namespace {
constexpr float WindowWidth = 320.f;
constexpr float WindowPadding = 16.f;
constexpr float WindowSpacing = 12.f;
constexpr float TitleHeight = 32.f;
constexpr unsigned TitleCharacterSize = 32;
constexpr float ProgressBarHeight = 16.f;
constexpr float ButtonHeight = 40.f;
constexpr float WindowHeight = 2.f * WindowPadding + TitleHeight +
                               ProgressBarHeight + 2.f * ButtonHeight +
                               3.f * WindowSpacing;
constexpr sf::Vector2f WindowSize{WindowWidth, WindowHeight};
constexpr unsigned ButtonCharacterSize = 16;
constexpr float StepButtonWidth =
    (WindowWidth - 2.f * WindowPadding - WindowSpacing) / 2.f;
constexpr sf::Color BackdropColor{0, 0, 0, 150};
constexpr sf::Color WindowColor{30, 30, 40};
constexpr sf::Color WindowOutlineColor{200, 200, 220};
constexpr float WindowOutlineThickness = 2.f;
constexpr sf::Color ProgressFillColor{200, 60, 60};
constexpr sf::Vector2f Center{0.5f, 0.5f};
} // namespace

void zorynth::UIDemoScreen::OnInitialize(const GameContext &context) {
  m_font = context.Assets.Load(catalog::FontsAlagardFont.GetKey());
  const Handle<UIElement> window = AddWindow();
  const Handle<VerticalContainer> content =
      window.Get().AddChild<VerticalContainer>();
  content.Get().SetPadding(WindowPadding);
  content.Get().SetSpacing(WindowSpacing);
  AddTitle(content.Get(), "Demo UI");
  m_progressBar = content.Get().AddChild<UIProgressBar>();
  m_progressBar.Get().SetSize({0.f, ProgressBarHeight});
  m_progressBar.Get().SetFillColor(ProgressFillColor);
  ChangeProgress(0);
  const Handle<HorizontalContainer> stepButtons =
      content.Get().AddChild<HorizontalContainer>();
  stepButtons.Get().SetSize({0.f, ButtonHeight});
  stepButtons.Get().SetSpacing(WindowSpacing);
  const sf::Vector2f stepButtonSize{StepButtonWidth, 0.f};
  m_decreaseButton = AddButton(stepButtons.Get(), "-", stepButtonSize);
  m_increaseButton = AddButton(stepButtons.Get(), "+", stepButtonSize);
  m_closeButton = AddButton(content.Get(), "Fermer", {0.f, ButtonHeight});
}

void zorynth::UIDemoScreen::OnButtonPressed(UIButton &button) {
  const Handle<UIButton> pressed = HandleOf(button);
  if (pressed == m_decreaseButton) {
    ChangeProgress(-1);
  } else if (pressed == m_increaseButton) {
    ChangeProgress(1);
  } else if (pressed == m_closeButton) {
    Close();
  }
}

zorynth::Handle<zorynth::UIElement> zorynth::UIDemoScreen::AddWindow() {
  const Handle<UIPanel> backdrop = AddChild<UIPanel>();
  backdrop.Get().SetBackgroundColor(BackdropColor);
  const Handle<UIPanel> window = backdrop.Get().AddChild<UIPanel>();
  window.Get().SetAnchors(Center, Center);
  window.Get().SetPivot(Center);
  window.Get().SetSize(WindowSize);
  window.Get().SetBackgroundColor(WindowColor);
  window.Get().SetOutlineColor(WindowOutlineColor);
  window.Get().SetOutlineThickness(WindowOutlineThickness);
  return window;
}

void zorynth::UIDemoScreen::AddTitle(UIElement &parent,
                                     std::string_view title) {
  const Handle<UIElement> titleSlot = parent.AddChild<UIElement>();
  titleSlot.Get().SetSize({0.f, TitleHeight});
  AddLabel(titleSlot.Get(), title, TitleCharacterSize);
}

zorynth::Handle<zorynth::UIButton>
zorynth::UIDemoScreen::AddButton(UIElement &parent, std::string_view label,
                                 sf::Vector2f size) {
  const Handle<UIButton> button = parent.AddChild<UIButton>();
  button.Get().SetSize(size);
  button.Get().Subscribe(HandleOf(*this));
  AddLabel(button.Get(), label, ButtonCharacterSize);
  return button;
}

void zorynth::UIDemoScreen::AddLabel(UIElement &parent, std::string_view label,
                                     unsigned characterSize) {
  const Handle<UIText> text = parent.AddChild<UIText>();
  text.Get().SetFont(m_font);
  text.Get().SetString(label);
  text.Get().SetCharacterSize(characterSize);
  text.Get().SetAlignment(Center);
}

void zorynth::UIDemoScreen::ChangeProgress(int stepDelta) {
  const int step = m_progressStep + stepDelta;
  if (step < 0 || step > ProgressStepCount) {
    return;
  }
  m_progressStep = step;
  m_progressBar.Get().SetProgress(static_cast<float>(m_progressStep) /
                                  static_cast<float>(ProgressStepCount));
}
