#include "assets/AssetManager.h"
#include "assets/Animation.h"
#include "assets/CameraShake.h"
#include "assets/DataSourcesAsset.h"
#include "assets/EntityWave.h"
#include "assets/FontAsset.h"
#include "assets/MusicAsset.h"
#include "assets/ParticleEffect.h"
#include "assets/ShaderAsset.h"
#include "assets/SoundAsset.h"
#include "assets/Skill.h"
#include "assets/SkillPool.h"
#include "assets/TextScroll.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "generated/AssetCatalog.h"
#include <cinttypes>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

namespace {
std::string FormatKey(std::uint64_t key) {
  char buffer[19];
  std::snprintf(buffer, sizeof(buffer), "0x%016" PRIx64, key);
  return buffer;
}

std::string Quote(std::string_view text) {
  return "'" + std::string(text) + "'";
}
} // namespace

static_assert((zorynth::AssetManager::TableSize &
               (zorynth::AssetManager::TableSize - 1)) == 0,
              "AssetManager::TableSize must be a power of two");
static_assert(zorynth::AssetManager::TableSize >
                  zorynth::AssetManager::MaxAssets,
              "AssetManager::TableSize must leave empty slots");

void zorynth::AssetManager::RegisterCatalog() {
  for (const AssetDeclaration<TextureAsset> *declaration :
       catalog::Textures) {
    Register(*declaration);
  }
  for (const AssetDeclaration<ShaderAsset> *declaration : catalog::Shaders) {
    Register(*declaration);
  }
  for (const AssetDeclaration<FontAsset> *declaration : catalog::Fonts) {
    Register(*declaration);
  }
  for (const AssetDeclaration<SoundAsset> *declaration : catalog::Sounds) {
    Register(*declaration);
  }
  for (const AssetDeclaration<MusicAsset> *declaration : catalog::Musics) {
    Register(*declaration);
  }
  for (const AssetDeclaration<EntityAsset> *declaration : catalog::Entities) {
    Register(*declaration);
  }
  for (const AssetDeclaration<SceneAsset> *declaration : catalog::Scenes) {
    Register(*declaration);
  }
  for (const AssetDeclaration<UIAsset> *declaration : catalog::UIs) {
    Register(*declaration);
  }
  for (const AssetDeclaration<DataSourcesAsset> *declaration :
       catalog::DataSourceAssets) {
    Register(*declaration);
  }
  for (const AssetDeclaration<AnimationAsset> *declaration :
       catalog::Animations) {
    Register(*declaration);
  }
  for (const AssetDeclaration<CameraShakeAsset> *declaration :
       catalog::CameraShakes) {
    Register(*declaration);
  }
  for (const AssetDeclaration<EntityWaveAsset> *declaration :
       catalog::EntityWaves) {
    Register(*declaration);
  }
  for (const AssetDeclaration<SkillAsset> *declaration : catalog::Skills) {
    Register(*declaration);
  }
  for (const AssetDeclaration<ParticleEffectAsset> *declaration :
       catalog::ParticleEffects) {
    Register(*declaration);
  }
  for (const AssetDeclaration<SkillPoolAsset> *declaration :
       catalog::SkillPools) {
    Register(*declaration);
  }
  for (const AssetDeclaration<TextScrollAsset> *declaration :
       catalog::TextScrolls) {
    Register(*declaration);
  }
}

void zorynth::AssetManager::Register(std::uint64_t key, std::string_view path,
                                     std::string_view name,
                                     std::uint32_t tags, AssetTypeId type) {
  if (key == AssetKey<Asset>::NullValue) {
    Fatal("AssetManager::Register: null key");
  }

  const std::size_t slot = FindSlot(key);
  const Entry &existing = m_entries[slot];
  if (existing.Key == key) {
    if (existing.Path == path) {
      Fatal("AssetManager::Register: asset " + Quote(path) +
            " is already registered");
    }
    Fatal("AssetManager::Register: hash collision between " +
          Quote(existing.Path) + " and " + Quote(path) + " (key " +
          FormatKey(key) + ")");
  }

  for (const Entry &entry : m_entries) {
    if (entry.Key == AssetKey<Asset>::NullValue) {
      continue;
    }
    if (entry.Path == path) {
      Fatal("AssetManager::Register: path " + Quote(path) +
            " is registered with another key");
    }
    if (entry.Name == name) {
      Fatal("AssetManager::Register: name " + Quote(name) + " is used by " +
            Quote(entry.Path) + " and " + Quote(path));
    }
  }

  if (m_count >= MaxAssets) {
    Fatal("AssetManager::Register: capacity exceeded (" +
          std::to_string(MaxAssets) + " assets)");
  }

  Entry &entry = m_entries[slot];
  entry.Key = key;
  entry.Path = path;
  entry.Name = name;
  entry.Tags = tags;
  entry.Type = type;
  m_count++;
}

std::uint64_t zorynth::AssetManager::RegisterFile(std::string_view path,
                                                  AssetTypeId type) {
  if (!IsCanonicalAssetPath(path)) {
    Fatal("AssetManager::RegisterFile: path " + Quote(path) +
          " must be relative, lowercase, '/' separated");
  }
  if (m_runtimePathCount >= MaxRuntimeAssets) {
    Fatal("AssetManager::RegisterFile: capacity exceeded (" +
          std::to_string(MaxRuntimeAssets) + " assets)");
  }
  std::string &storedPath = m_runtimePaths[m_runtimePathCount];
  storedPath = path;
  const std::uint64_t key = HashFnv1a(storedPath);
  Register(key, storedPath, storedPath, 0, type);
  m_runtimePathCount++;
  return key;
}

int zorynth::AssetManager::RegisterUnlistedFiles(std::string_view folder,
                                                std::string_view extension,
                                                AssetTypeId type) {
  std::error_code error;
  std::filesystem::recursive_directory_iterator files(
      std::filesystem::path(folder), error);
  int registered = 0;
  for (const std::filesystem::directory_entry &file : files) {
    const std::string path = file.path().generic_string();
    if (!file.is_regular_file() || !path.ends_with(extension) ||
        !IsCanonicalAssetPath(path) || IsRegistered(path)) {
      continue;
    }
    RegisterFile(path, type);
    registered++;
  }
  return registered;
}

std::string_view
zorynth::AssetManager::GetRuntimeFile(std::size_t index) const {
  if (index >= m_runtimePathCount) {
    Fatal("AssetManager::GetRuntimeFile: index out of range");
  }
  return m_runtimePaths[index];
}

bool zorynth::AssetManager::IsRegistered(std::string_view path) const {
  return m_entries[FindSlot(HashFnv1a(path))].Path == path;
}

std::size_t zorynth::AssetManager::FindSlot(std::uint64_t key) const {
  constexpr std::size_t Mask = TableSize - 1;
  std::size_t slot = static_cast<std::size_t>(key) & Mask;
  while (m_entries[slot].Key != AssetKey<Asset>::NullValue &&
         m_entries[slot].Key != key) {
    slot = (slot + 1) & Mask;
  }
  return slot;
}

const zorynth::AssetManager::Entry *
zorynth::AssetManager::Find(std::uint64_t key, AssetTypeId type) const {
  if (key == AssetKey<Asset>::NullValue) {
    return nullptr;
  }
  const Entry &entry = m_entries[FindSlot(key)];
  if (entry.Key != key || entry.Type != type) {
    return nullptr;
  }
  return &entry;
}

const zorynth::AssetManager::Entry &
zorynth::AssetManager::Get(std::uint64_t key, AssetTypeId type) const {
  const Entry *entry = Find(key, type);
  if (entry != nullptr) {
    return *entry;
  }
  if (key == AssetKey<Asset>::NullValue) {
    Fatal("AssetManager: null key");
  }
  const Entry &other = m_entries[FindSlot(key)];
  if (other.Key == key) {
    Fatal("AssetManager: asset " + Quote(other.Path) +
          " is registered with another type");
  }
  Fatal("AssetManager: unknown key " + FormatKey(key) +
        ", is the file in the assets folder?");
}

zorynth::AssetManager::Entry &
zorynth::AssetManager::GetEntry(std::uint64_t key, AssetTypeId type) {
  return const_cast<Entry &>(std::as_const(*this).Get(key, type));
}

void zorynth::AssetManager::FatalLoadFailed(const Entry &entry) {
  std::error_code error;
  const std::filesystem::path directory = std::filesystem::current_path(error);
  Fatal("AssetManager::Load: cannot load " + Quote(entry.Path) + " (key " +
        FormatKey(entry.Key) + ") from working directory " +
        Quote(error ? "?" : directory.generic_string()) +
        ", the game must be launched from the project root");
}

std::size_t zorynth::AssetManager::CollectUnused() {
  std::size_t total = 0;
  std::size_t collected = 0;
  do {
    collected = CollectUnusedPass();
    total += collected;
  } while (collected > 0);
  return total;
}

std::size_t zorynth::AssetManager::CollectUnusedPass() {
  std::size_t collected = 0;
  for (Entry &entry : m_entries) {
    if (entry.Instance.IsValid() && !entry.Instance->IsUsed()) {
      entry.Instance.Reset();
      collected++;
    }
  }
  return collected + CollectUnusedRetired();
}

std::size_t zorynth::AssetManager::CollectUnusedRetired() {
  std::size_t kept = 0;
  std::size_t collected = 0;
  for (std::size_t index = 0; index < m_retiredCount; index++) {
    if (m_retired[index]->IsUsed()) {
      if (kept != index) {
        m_retired[kept] = std::move(m_retired[index]);
      }
      kept++;
    } else {
      m_retired[index].Reset();
      collected++;
    }
  }
  m_retiredCount = kept;
  return collected;
}

void zorynth::AssetManager::Retire(Entry &entry) {
  if (!entry.Instance.IsValid()) {
    return;
  }
  if (!entry.Instance->IsUsed()) {
    entry.Instance.Reset();
    return;
  }
  if (m_retiredCount >= MaxRetiredAssets) {
    Fatal("AssetManager::Reload: too many reloaded assets still in use");
  }
  m_retired[m_retiredCount] = std::move(entry.Instance);
  m_retiredCount++;
}

std::uint64_t zorynth::AssetManager::FindKeyByPath(std::string_view path,
                                                   AssetTypeId type) const {
  const Entry *entry = Find(HashFnv1a(path), type);
  if (entry == nullptr || entry->Path != path) {
    return AssetKey<Asset>::NullValue;
  }
  return entry->Key;
}

std::uint64_t zorynth::AssetManager::FindKeyByName(std::string_view name,
                                                   AssetTypeId type) const {
  for (const Entry &entry : m_entries) {
    if (entry.Key != AssetKey<Asset>::NullValue && entry.Name == name) {
      return entry.Type == type ? entry.Key : AssetKey<Asset>::NullValue;
    }
  }
  return AssetKey<Asset>::NullValue;
}

std::size_t
zorynth::AssetManager::FindKeysByTag(AssetTag tag, AssetTypeId type,
                                     std::uint64_t (&keys)[MaxAssets]) const {
  const Entry *found[MaxAssets]{};
  std::size_t count = 0;
  for (std::size_t slot = 0; slot < TableSize; slot++) {
    const Entry &entry = m_entries[slot];
    if (entry.Key != AssetKey<Asset>::NullValue && entry.Type == type &&
        HasTag(entry.Tags, tag)) {
      InsertSortedByPath(found, count, entry);
      count++;
    }
  }
  for (std::size_t index = 0; index < count; index++) {
    keys[index] = found[index]->Key;
  }
  return count;
}

void zorynth::AssetManager::InsertSortedByPath(
    const Entry *(&sorted)[MaxAssets], std::size_t count, const Entry &entry) {
  std::size_t index = count;
  while (index > 0 && sorted[index - 1]->Path > entry.Path) {
    sorted[index] = sorted[index - 1];
    index--;
  }
  sorted[index] = &entry;
}
