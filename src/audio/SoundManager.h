#ifndef __SOUND_MANAGER
#define __SOUND_MANAGER

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/RandomGenerator.h"
#include <SFML/Audio/Sound.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <optional>

namespace zorynth {
class SoundManager {
public:
  static constexpr int MaxVoices = 32;
  static constexpr int MaxRecentSounds = 32;
  static constexpr int DefaultMaxInstances = 3;
  static constexpr float DefaultVolume = 70.f;
  static constexpr float MinPitch = 0.94f;
  static constexpr float MaxPitch = 1.06f;

  void Update();
  bool Play(const AssetHandle<SoundAsset> &sound);
  bool PlayPriority(const AssetHandle<SoundAsset> &sound);
  void StopAll();

  void SetVolume(float volume);
  float GetVolume() const { return m_volume; }
  void SetMaxInstances(int maxInstances);
  int GetMaxInstances() const { return m_maxInstances; }
  void SetMinInterval(sf::Time minInterval) { m_minInterval = minInterval; }
  sf::Time GetMinInterval() const { return m_minInterval; }
  int GetPlayingCount() const;

private:
  struct Voice {
    std::optional<sf::Sound> Sound;
    AssetHandle<SoundAsset> Asset;
    bool IsPriority = false;
  };

  struct RecentSound {
    AssetHandle<SoundAsset> Asset;
    sf::Time PlayedAt = sf::Time::Zero;
  };

  bool IsPlaying(const Voice &voice) const;
  int CountInstances(const AssetHandle<SoundAsset> &sound) const;
  bool IsTooSoon(const AssetHandle<SoundAsset> &sound) const;
  int FindFreeVoice() const;
  int FindStealableVoice() const;
  void StartVoice(int index, const AssetHandle<SoundAsset> &sound,
                  bool isPriority);
  void RememberPlayed(const AssetHandle<SoundAsset> &sound);

  Voice m_voices[MaxVoices]{};
  RecentSound m_recent[MaxRecentSounds]{};
  int m_nextRecent = 0;
  float m_volume = DefaultVolume;
  int m_maxInstances = DefaultMaxInstances;
  sf::Time m_minInterval = sf::milliseconds(50);
  sf::Clock m_clock;
  RandomGenerator m_random;
};
} // namespace zorynth

#endif // __SOUND_MANAGER
