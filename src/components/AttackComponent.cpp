#include "components/AttackComponent.h"
#include "core/FieldVisitor.h"

void zorynth::AttackComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("auto_trigger", m_isAutoTrigger);
}
