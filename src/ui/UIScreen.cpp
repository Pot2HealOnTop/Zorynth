#include "ui/UIScreen.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "ui/UIElementType.h"

namespace {
const zorynth::UIElementRegistration<zorynth::UIScreen>
    Registration("UIScreen");
} // namespace

void zorynth::UIScreen::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("modal", m_isModal);
  visitor.Field("on_cancel", m_onCancel);
}

void zorynth::UIScreen::OnInitialize(const GameContext &context) {
  m_onCancel.Bind(context.DataSources, *this);
}

void zorynth::UIScreen::OnCleanUp(const GameContext &) { m_onCancel.Unbind(); }

void zorynth::UIScreen::Cancel() {
  if (m_onCancel.IsBound()) {
    m_onCancel.Execute();
  }
  OnCancel();
}
