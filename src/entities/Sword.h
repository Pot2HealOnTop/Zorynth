#ifndef __SWORD
#define __SWORD

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "components/OrbitComponent.h"
#include "components/SlashComponent.h"
#include "components/SlashTrailComponent.h"
#include "components/SpriteComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Handle.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <cstdint>

namespace zorynth {
struct SwordStats {
  sf::IntRect Area{};
  float TexelSize = 3.f;
  float HiltGap = 8.f;
  float DamageAmount = 10.f;
  sf::Time Cooldown = sf::seconds(1.f);
  sf::Time SlashDuration = sf::seconds(0.2f);
  sf::Angle SlashMinArc = sf::degrees(90.f);
  sf::Angle SlashMaxArc = sf::degrees(180.f);
  sf::Angle SlashMargin = sf::degrees(20.f);
  sf::Angle OrbitSpeed = sf::degrees(180.f);
  sf::Color TrailColor = sf::Color::White;
  std::uint32_t TargetMask = 0;
};

class Sword : public Entity {
public:
  Sword(World &world, AssetHandle<TextureAsset> texture,
        const SwordStats &stats);

  void Attach(Handle<Transform> holder);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  AssetHandle<TextureAsset> m_texture;
  OwningHandle<Transform> m_pivot;
  OwningHandle<Transform> m_blade;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<OrbitComponent> m_orbit;
  OwningHandle<TargetSensorComponent> m_sensor;
  OwningHandle<SlashComponent> m_slash;
  OwningHandle<SlashTrailComponent> m_trail;
};
} // namespace zorynth

#endif // __SWORD
