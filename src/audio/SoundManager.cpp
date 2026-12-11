#include "audio/SoundManager.h"
#include "core/Fatal.h"

void zorynth::SoundManager::Update() {
  for (int index = 0; index < MaxVoices; index++) {
    Voice &voice = m_voices[index];
    if (voice.Sound.has_value() && !IsPlaying(voice)) {
      voice.Sound.reset();
      voice.Asset.Reset();
      voice.IsPriority = false;
    }
  }
}

bool zorynth::SoundManager::Play(const AssetHandle<SoundAsset> &sound) {
  if (!sound.IsValid() || CountInstances(sound) >= m_maxInstances ||
      IsTooSoon(sound)) {
    return false;
  }
  const int index = FindFreeVoice();
  if (index < 0) {
    return false;
  }
  StartVoice(index, sound, false);
  return true;
}

bool zorynth::SoundManager::PlayPriority(const AssetHandle<SoundAsset> &sound) {
  if (!sound.IsValid()) {
    return false;
  }
  const int index = FindStealableVoice();
  if (index < 0) {
    return false;
  }
  StartVoice(index, sound, true);
  return true;
}

void zorynth::SoundManager::StopAll() {
  for (int index = 0; index < MaxVoices; index++) {
    m_voices[index].Sound.reset();
    m_voices[index].Asset.Reset();
    m_voices[index].IsPriority = false;
  }
}

void zorynth::SoundManager::SetVolume(float volume) {
  if (volume < 0.f || volume > 100.f) {
    Fatal("SoundManager::SetVolume: volume must be between 0 and 100");
  }
  m_volume = volume;
}

void zorynth::SoundManager::SetMaxInstances(int maxInstances) {
  if (maxInstances <= 0) {
    Fatal("SoundManager::SetMaxInstances: must be positive");
  }
  m_maxInstances = maxInstances;
}

int zorynth::SoundManager::GetPlayingCount() const {
  int count = 0;
  for (int index = 0; index < MaxVoices; index++) {
    if (IsPlaying(m_voices[index])) {
      count++;
    }
  }
  return count;
}

bool zorynth::SoundManager::IsPlaying(const Voice &voice) const {
  return voice.Sound.has_value() &&
         voice.Sound->getStatus() == sf::SoundSource::Status::Playing;
}

int zorynth::SoundManager::CountInstances(
    const AssetHandle<SoundAsset> &sound) const {
  int count = 0;
  for (int index = 0; index < MaxVoices; index++) {
    const Voice &voice = m_voices[index];
    if (IsPlaying(voice) && voice.Asset == sound) {
      count++;
    }
  }
  return count;
}

bool zorynth::SoundManager::IsTooSoon(
    const AssetHandle<SoundAsset> &sound) const {
  const sf::Time now = m_clock.getElapsedTime();
  for (int index = 0; index < MaxRecentSounds; index++) {
    const RecentSound &recent = m_recent[index];
    if (recent.Asset == sound && now - recent.PlayedAt < m_minInterval) {
      return true;
    }
  }
  return false;
}

int zorynth::SoundManager::FindFreeVoice() const {
  for (int index = 0; index < MaxVoices; index++) {
    if (!IsPlaying(m_voices[index])) {
      return index;
    }
  }
  return -1;
}

int zorynth::SoundManager::FindStealableVoice() const {
  const int freeIndex = FindFreeVoice();
  if (freeIndex >= 0) {
    return freeIndex;
  }
  for (int index = 0; index < MaxVoices; index++) {
    if (!m_voices[index].IsPriority) {
      return index;
    }
  }
  return -1;
}

void zorynth::SoundManager::StartVoice(int index,
                                       const AssetHandle<SoundAsset> &sound,
                                       bool isPriority) {
  Voice &voice = m_voices[index];
  voice.Asset = sound;
  voice.IsPriority = isPriority;
  voice.Sound.emplace(sound->GetBuffer());
  voice.Sound->setVolume(m_volume);
  voice.Sound->setPitch(m_random.NextFloat(MinPitch, MaxPitch));
  voice.Sound->play();
  RememberPlayed(sound);
}

void zorynth::SoundManager::RememberPlayed(
    const AssetHandle<SoundAsset> &sound) {
  for (int index = 0; index < MaxRecentSounds; index++) {
    if (m_recent[index].Asset == sound) {
      m_recent[index].PlayedAt = m_clock.getElapsedTime();
      return;
    }
  }
  m_recent[m_nextRecent] = {sound, m_clock.getElapsedTime()};
  m_nextRecent = (m_nextRecent + 1) % MaxRecentSounds;
}
