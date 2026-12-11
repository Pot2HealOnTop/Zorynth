#ifndef __MUSIC_MANAGER
#define __MUSIC_MANAGER

#include "assets/AssetHandle.h"
#include "assets/MusicAsset.h"
#include <SFML/Audio/Music.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class MusicManager {
public:
  static constexpr int TrackCount = 2;
  static constexpr float DefaultVolume = 50.f;

  void Update();
  void CrossFadeTo(const AssetHandle<MusicAsset> &music, sf::Time fade);
  void Stop();

  void SetVolume(float volume);
  float GetVolume() const { return m_volume; }
  const AssetHandle<MusicAsset> &GetCurrent() const {
    return m_tracks[m_current].Asset;
  }
  bool IsFading() const { return m_isFading; }

private:
  struct Track {
    sf::Music Music;
    AssetHandle<MusicAsset> Asset;
  };

  void StopTrack(Track &track);
  void ApplyVolumes(float progress);

  Track m_tracks[TrackCount]{};
  int m_current = 0;
  float m_volume = DefaultVolume;
  bool m_isFading = false;
  sf::Time m_fadeDuration = sf::Time::Zero;
  sf::Clock m_fadeClock;
};
} // namespace zorynth

#endif // __MUSIC_MANAGER
