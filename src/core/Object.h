#ifndef __OBJECT
#define __OBJECT

#include <cstdint>
#include <limits>

namespace zorynth {
class ObjectRegistry;

struct ObjectId {
  static constexpr std::uint32_t InvalidIndex =
      std::numeric_limits<std::uint32_t>::max();

  std::uint32_t Index = InvalidIndex;
  std::uint32_t Generation = 0;

  bool operator==(const ObjectId &) const = default;
};

class Object {
public:
  Object();
  Object(const Object &) = delete;
  Object(Object &&) = delete;
  Object &operator=(const Object &) = delete;
  Object &operator=(Object &&) = delete;
  virtual ~Object() = default;

  ObjectId GetId() const { return m_id; }
  ObjectRegistry *GetRegistry() const { return m_registry; }

private:
  friend class ObjectRegistry;

  ObjectRegistry *m_registry = nullptr;
  ObjectId m_id{};
};
} // namespace zorynth

#endif // __OBJECT
