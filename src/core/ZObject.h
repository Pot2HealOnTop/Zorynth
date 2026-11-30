#ifndef __ZOBJECT
#define __ZOBJECT

#include <cstdint>
#include <limits>

namespace zorynth {
class ZObjectRegistry;

struct ZObjectId {
  static constexpr std::uint32_t InvalidIndex =
      std::numeric_limits<std::uint32_t>::max();

  std::uint32_t Index = InvalidIndex;
  std::uint32_t Generation = 0;

  bool operator==(const ZObjectId &) const = default;
};

class ZObject {
public:
  ZObject();
  ZObject(const ZObject &) = delete;
  ZObject(ZObject &&) = delete;
  ZObject &operator=(const ZObject &) = delete;
  ZObject &operator=(ZObject &&) = delete;
  virtual ~ZObject() = default;

  ZObjectId GetId() const { return m_id; }
  ZObjectRegistry *GetRegistry() const { return m_registry; }

private:
  friend class ZObjectRegistry;

  ZObjectRegistry *m_registry = nullptr;
  ZObjectId m_id{};
};
} // namespace zorynth

#endif // __ZOBJECT
