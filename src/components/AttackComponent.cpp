#include "components/AttackComponent.h"
#include "components/SpriteComponent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::AttackComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("auto_trigger", m_isAutoTrigger);
  Handle<SpriteComponent> visual = m_visual;
  visitor.Field("visual", visual);
  SetVisual(visual);
}

void zorynth::AttackComponent::SetVisual(Handle<SpriteComponent> visual) {
  if (visual.IsValid() && visual.Get().GetOwner() != GetOwner()) {
    Fatal("AttackComponent::SetVisual: visual owned by another entity");
  }
  m_visual = visual;
}

void zorynth::AttackComponent::SetVisualVisible(bool isVisible) {
  if (m_visual.IsValid()) {
    m_visual.Get().SetVisible(isVisible);
  }
}
