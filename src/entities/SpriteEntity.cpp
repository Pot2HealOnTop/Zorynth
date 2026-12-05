#include "entities/SpriteEntity.h"

zorynth::SpriteEntity::SpriteEntity(World &world,
                                    const AssetHandle<TextureAsset> &texture)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()) {
  m_sprite->SetTransform(m_transform.GetHandle());
  m_sprite->SetTexture(texture);
}

zorynth::SpriteEntity::SpriteEntity(World &world,
                                    const AssetHandle<TextureAsset> &texture,
                                    sf::IntRect area)
    : Entity(world), m_transform(CreateComponent<Transform>()),
      m_sprite(CreateComponent<SpriteComponent>()) {
  m_sprite->SetTransform(m_transform.GetHandle());
  m_sprite->SetTexture(texture, area);
}

void zorynth::SpriteEntity::Initialize_impl(const GameContext &) {}

void zorynth::SpriteEntity::Update_impl(const GameContext &) {}

void zorynth::SpriteEntity::CleanUp_impl(const GameContext &) {}
