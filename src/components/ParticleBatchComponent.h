#ifndef __PARTICLE_BATCH_COMPONENT
#define __PARTICLE_BATCH_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "assets/ShaderAsset.h"
#include "components/RenderableComponent.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexBuffer.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class ParticleBatchComponent : public RenderableComponent {
public:
  static constexpr int MaxParticles = 1024;
  static constexpr int VerticesPerParticle = 6;
  static constexpr int MaxVertices = MaxParticles * VerticesPerParticle;

  explicit ParticleBatchComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;

  void SetEffect(const AssetHandle<ParticleEffectAsset> &effect);
  const AssetHandle<ParticleEffectAsset> &GetEffect() const { return m_effect; }

  void Emit(sf::Vector2f position, sf::Vector2f direction);

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
  const sf::Drawable &GetDrawable() const override { return m_vertexBuffer; }
  sf::FloatRect GetDrawableBounds() const override { return m_bounds; }

private:
  void WriteParticle(sf::Vector2f position, sf::Vector2f velocity,
                     int colorIndex);
  sf::Vector2f ComputeEmitOffset() const;
  int PickColorIndex() const;
  void ExtendBounds(sf::Vector2f position);
  void MarkDirty(int firstVertex, int endVertex);
  void UploadDirtyVertices();
  void RewindWhenIdle();
  bool IsIdle() const;

  AssetHandle<ParticleEffectAsset> m_effect;
  AssetHandle<ShaderAsset> m_shader;
  sf::VertexBuffer m_vertexBuffer{sf::PrimitiveType::Triangles,
                                  sf::VertexBuffer::Usage::Stream};
  sf::Vertex m_vertices[MaxVertices]{};
  int m_nextParticle = 0;
  int m_dirtyFirstVertex = MaxVertices;
  int m_dirtyEndVertex = 0;
  sf::Time m_time = sf::Time::Zero;
  sf::Time m_lastEmitTime = sf::Time::Zero;
  sf::FloatRect m_bounds;
  bool m_hasBounds = false;
};
} // namespace zorynth

#endif // __PARTICLE_BATCH_COMPONENT
