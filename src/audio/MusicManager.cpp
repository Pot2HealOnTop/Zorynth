#include "audio/MusicManager.h"
#include "core/Fatal.h"
#include <filesystem>

void zorynth::MusicManager::Update() {
  if (!m_isFading) {
    return;
  }
  const float progress = m_fadeDuration > sf::Time::Zero
                             ? m_fadeClock.getElapsedTime() / m_fadeDuration
                             : 1.f;
  if (progress < 1.f) {
    ApplyVolumes(progress);
    return;
  }
  ApplyVolumes(1.f);
  StopTrack(m_tracks[(m_current + 1) % TrackCount]);
  m_isFading = false;
}

void zorynth::MusicManager::CrossFadeTo(const AssetHandle<MusicAsset> &music,
                                        sf::Time fade) {
  if (!music.IsValid() || music == m_tracks[m_current].Asset) {
    return;
  }
  if (fade < sf::Time::Zero) {
    Fatal("MusicManager::CrossFadeTo: negative fade");
  }
  const int next = (m_current + 1) % TrackCount;
  Track &track = m_tracks[next];
  StopTrack(track);
  if (!track.Music.openFromFile(std::filesystem::path(music->GetPath()))) {
    Fatal("MusicManager::CrossFadeTo: cannot open " + music->GetPath());
  }
  track.Asset = music;
  track.Music.setLooping(true);
  track.Music.setVolume(0.f);
  track.Music.play();
  m_current = next;
  m_fadeDuration = fade;
  m_fadeClock.restart();
  m_isFading = true;
  Update();
}

void zorynth::MusicManager::Stop() {
  for (int index = 0; index < TrackCount; index++) {
    StopTrack(m_tracks[index]);
  }
  m_isFading = false;
}

void zorynth::MusicManager::SetVolume(float volume) {
  if (volume < 0.f || volume > 100.f) {
    Fatal("MusicManager::SetVolume: volume must be between 0 and 100");
  }
  m_volume = volume;
  if (!m_isFading) {
    ApplyVolumes(1.f);
  }
}

void zorynth::MusicManager::StopTrack(Track &track) {
  track.Music.stop();
  track.Asset.Reset();
}

void zorynth::MusicManager::ApplyVolumes(float progress) {
  Track &incoming = m_tracks[m_current];
  Track &outgoing = m_tracks[(m_current + 1) % TrackCount];
  incoming.Music.setVolume(m_volume * progress);
  outgoing.Music.setVolume(m_volume * (1.f - progress));
}
