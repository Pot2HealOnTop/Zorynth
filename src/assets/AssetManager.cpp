#include "assets/AssetManager.h"
#include "assets/ShaderAsset.h"
#include "core/Fatal.h"
#include "generated/AssetCatalog.h"
#include <algorithm>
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
  std::size_t collected = 0;
  for (Entry &entry : m_entries) {
    if (entry.Instance.IsValid() && !entry.Instance->IsUsed()) {
      entry.Instance.Reset();
      collected++;
    }
  }
  return collected;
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

std::vector<std::uint64_t>
zorynth::AssetManager::FindKeysByTag(AssetTag tag, AssetTypeId type) const {
  std::vector<const Entry *> found;
  for (const Entry &entry : m_entries) {
    if (entry.Key != AssetKey<Asset>::NullValue && entry.Type == type &&
        HasTag(entry.Tags, tag)) {
      found.push_back(&entry);
    }
  }
  std::sort(found.begin(), found.end(), [](const Entry *a, const Entry *b) {
    return a->Path < b->Path;
  });

  std::vector<std::uint64_t> keys;
  keys.reserve(found.size());
  for (const Entry *entry : found) {
    keys.push_back(entry->Key);
  }
  return keys;
}
