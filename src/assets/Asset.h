#ifndef __ASSET
#define __ASSET

#include "assets/AssetKey.h"
#include "core/ZObject.h"
#include <cstdint>

namespace zorynth {
template <typename T> class AssetHandle;

class Asset : public ZObject {
public:
  std::uint64_t GetKeyValue() const { return m_keyValue; }
  std::uint32_t GetUseCount() const { return m_useCount; }
  bool IsUsed() const { return m_useCount > 0; }

protected:
  template <typename T>
  explicit Asset(AssetKey<T> key) : Asset(key.GetValue()) {}

private:
  template <typename> friend class AssetHandle;

  explicit Asset(std::uint64_t keyValue);

  void AddUse() const;
  void RemoveUse() const;

  std::uint64_t m_keyValue;
  mutable std::uint32_t m_useCount = 0;
};
} // namespace zorynth

#endif // __ASSET
