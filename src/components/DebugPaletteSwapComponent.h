#ifndef __DEBUG_PALETTE_SWAP_COMPONENT
#define __DEBUG_PALETTE_SWAP_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class SpriteComponent;

class DebugPaletteSwapComponent : public Component {
public:
  explicit DebugPaletteSwapComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSprite(Handle<SpriteComponent> sprite);
  Handle<SpriteComponent> GetSprite() { return m_sprite; }
  Handle<const SpriteComponent> GetSprite() const { return m_sprite; }

private:
  Handle<SpriteComponent> m_sprite;
};
} // namespace zorynth

#endif // __DEBUG_PALETTE_SWAP_COMPONENT
