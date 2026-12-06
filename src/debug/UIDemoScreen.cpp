#include "debug/UIDemoScreen.h"
#include "core/Fatal.h"
#include "ui/UIButton.h"
#include "ui/UIProgressBar.h"
#include <string>

void zorynth::UIDemoScreen::OnInitialize(const GameContext &) {
  m_progressBar = FindChild<UIProgressBar>("progress_bar");
  if (!m_progressBar.IsValid()) {
    Fatal("UIDemoScreen::OnInitialize: layout has no 'progress_bar'");
  }
  m_decreaseButton = FindButton("decrease");
  m_increaseButton = FindButton("increase");
  m_closeButton = FindButton("close");
  ChangeProgress(0);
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

zorynth::Handle<zorynth::UIButton>
zorynth::UIDemoScreen::FindButton(std::string_view name) {
  const Handle<UIButton> button = FindChild<UIButton>(name);
  if (!button.IsValid()) {
    Fatal("UIDemoScreen::FindButton: layout has no button '" +
          std::string(name) + "'");
  }
  button.Get().Subscribe(HandleOf(*this));
  return button;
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
