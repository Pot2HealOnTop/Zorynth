#include "ui/UIScreen.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"

namespace {
const zorynth::UIElementRegistration<zorynth::UIScreen>
    Registration("UIScreen");
} // namespace

void zorynth::UIScreen::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("modal", m_isModal);
}
