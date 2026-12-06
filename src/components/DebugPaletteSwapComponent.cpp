#include "components/DebugPaletteSwapComponent.h"
#include "components/SpriteComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"

namespace {
const zorynth::ComponentRegistration<zorynth::DebugPaletteSwapComponent>
    Registration("DebugPaletteSwapComponent");
} // namespace

zorynth::DebugPaletteSwapComponent::DebugPaletteSwapComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DebugPaletteSwapComponent::Initialize(const GameContext &) {}

void zorynth::DebugPaletteSwapComponent::Update(
    [[maybe_unused]] const GameContext &context) {
#ifdef ZORYNTH_DEBUG
  if (!m_sprite.IsValid() ||
      !context.Input.GetDebugActionMap().SwapPalette.IsPressedThisFrame()) {
    return;
  }
  SpriteComponent &sprite = m_sprite.Get();
  const int rowCount = sprite.GetPaletteRowCount();
  if (rowCount > 0) {
    sprite.SetPaletteRow((sprite.GetPaletteRow() + 1) % rowCount);
  }
#endif
}

void zorynth::DebugPaletteSwapComponent::CleanUp(const GameContext &) {}

void zorynth::DebugPaletteSwapComponent::SetSprite(
    Handle<SpriteComponent> sprite) {
  if (sprite.IsValid() && sprite.Get().GetOwner() != GetOwner()) {
    Fatal("DebugPaletteSwapComponent::SetSprite: sprite owned by another "
          "entity");
  }
  m_sprite = sprite;
}

void zorynth::DebugPaletteSwapComponent::Describe(FieldVisitor &visitor) {
  Handle<SpriteComponent> sprite = m_sprite;
  visitor.Field("sprite", sprite);
  SetSprite(sprite);
}
