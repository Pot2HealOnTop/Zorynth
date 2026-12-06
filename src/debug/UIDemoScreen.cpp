#include "debug/UIDemoScreen.h"
#include "core/Fatal.h"
#include "data/ValueDataSource.h"
#include "ui/UIButton.h"
#include <cmath>
#include <string>

void zorynth::UIDemoScreen::OnInitialize(const GameContext &context) {
  UIScreen::OnInitialize(context);
  m_decreaseButton = FindButton("decrease");
  m_increaseButton = FindButton("increase");
  m_closeButton = FindButton("close");
  const float progress = FindProgressSource().GetValue();
  m_progressStep = static_cast<int>(
      std::lround(progress * static_cast<float>(ProgressStepCount)));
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

zorynth::ValueDataSource<float> &
zorynth::UIDemoScreen::FindProgressSource() const {
  auto *source = dynamic_cast<ValueDataSource<float> *>(
      FindLocalSource(ProgressSourceName));
  if (source == nullptr) {
    Fatal("UIDemoScreen::FindProgressSource: layout has no float source '" +
          std::string(ProgressSourceName) + "'");
  }
  return *source;
}

void zorynth::UIDemoScreen::ChangeProgress(int stepDelta) {
  const int step = m_progressStep + stepDelta;
  if (step < 0 || step > ProgressStepCount) {
    return;
  }
  m_progressStep = step;
  FindProgressSource().Set(static_cast<float>(m_progressStep) /
                           static_cast<float>(ProgressStepCount));
}
