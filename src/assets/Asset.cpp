#include "assets/Asset.h"
#include "core/Fatal.h"
#include <limits>

zorynth::Asset::Asset(std::uint64_t keyValue) : m_keyValue(keyValue) {
  if (m_keyValue == AssetKey<Asset>::NullValue) {
    Fatal("Asset: null key");
  }
}

void zorynth::Asset::AddUse() const {
  if (m_useCount == std::numeric_limits<std::uint32_t>::max()) {
    Fatal("Asset::AddUse: use count overflow");
  }
  m_useCount++;
}

void zorynth::Asset::RemoveUse() const {
  if (m_useCount == 0) {
    Fatal("Asset::RemoveUse: asset is not used");
  }
  m_useCount--;
}
