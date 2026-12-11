#ifndef __PLAY_MUSIC_COMPONENT
#define __PLAY_MUSIC_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/MusicAsset.h"
#include "core/Component.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class PlayMusicComponent : public Component {
public:
  explicit PlayMusicComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetMusic(const AssetHandle<MusicAsset> &music) { m_music = music; }
  const AssetHandle<MusicAsset> &GetMusic() const { return m_music; }
  void SetFade(sf::Time fade);
  sf::Time GetFade() const { return m_fade; }

private:
  AssetHandle<MusicAsset> m_music;
  sf::Time m_fade = sf::seconds(1.5f);
};
} // namespace zorynth

#endif // __PLAY_MUSIC_COMPONENT
