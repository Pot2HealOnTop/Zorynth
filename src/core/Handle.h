#ifndef __HANDLE
#define __HANDLE

#include "core/Fatal.h"
#include "core/ZObjectRegistry.h"
#include <memory>
#include <source_location>
#include <type_traits>
#include <utility>

namespace zorynth {
template <typename T> class OwningHandle;

template <typename T> class Handle {
public:
  Handle() = default;

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  Handle(const Handle<U> &other)
      : m_registry(other.m_registry), m_id(other.m_id) {}

  static Handle From(T &object) {
    return Handle(object.GetRegistry(), object.GetId());
  }

  T &Get(const std::source_location &location =
             std::source_location::current()) const {
    T *object = Resolve();
    if (object == nullptr) [[unlikely]] {
      FatalInvalidHandle(typeid(T), m_id, location);
    }
    return *object;
  }

  template <typename U>
    requires(std::is_const_v<U> || !std::is_const_v<T>)
  Handle<U> Cast() const {
    U *casted = dynamic_cast<U *>(Resolve());
    return casted ? Handle<U>::From(*casted) : Handle<U>();
  }

  bool IsValid() const { return Resolve() != nullptr; }
  explicit operator bool() const { return IsValid(); }
  void Reset() { *this = Handle(); }
  ZObjectId GetId() const { return m_id; }

  template <typename U> bool operator==(const Handle<U> &other) const {
    return m_registry == other.m_registry && m_id == other.m_id;
  }

private:
  template <typename> friend class Handle;
  template <typename> friend class OwningHandle;

  Handle(ZObjectRegistry *registry, ZObjectId id)
      : m_registry(registry), m_id(id) {}

  T *Resolve() const {
    static_assert(std::is_base_of_v<ZObject, T>,
                  "T must derive from zorynth::ZObject");
    if (m_registry == nullptr) {
      return nullptr;
    }
    return static_cast<T *>(m_registry->Resolve(m_id));
  }

  ZObjectRegistry *m_registry = nullptr;
  ZObjectId m_id{};
};

template <typename T> Handle<T> HandleOf(T &object) {
  return Handle<T>::From(object);
}

template <typename T> class OwningHandle {
  static_assert(!std::is_const_v<T>,
                "OwningHandle<const T> is not allowed, use Handle<const T>");

public:
  OwningHandle() = default;
  OwningHandle(const OwningHandle &) = delete;
  OwningHandle &operator=(const OwningHandle &) = delete;

  OwningHandle(OwningHandle &&other) noexcept
      : m_handle(std::exchange(other.m_handle, {})) {}

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  OwningHandle(OwningHandle<U> &&other) noexcept
      : m_handle(std::exchange(other.m_handle, {})) {}

  OwningHandle &operator=(OwningHandle &&other) noexcept {
    if (this != &other) {
      Reset();
      m_handle = std::exchange(other.m_handle, {});
    }
    return *this;
  }

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  OwningHandle &operator=(OwningHandle<U> &&other) noexcept {
    Reset();
    m_handle = std::exchange(other.m_handle, {});
    return *this;
  }

  ~OwningHandle() { Reset(); }

  template <typename... Args>
  static OwningHandle Create(ZObjectRegistry &registry, Args &&...args) {
    static_assert(std::is_base_of_v<ZObject, T>,
                  "T must derive from zorynth::ZObject");
    const ZObjectId id = registry.Reserve();
    std::unique_ptr<T> object;
    try {
      object = std::make_unique<T>(std::forward<Args>(args)...);
    } catch (...) {
      registry.CancelReservation(id);
      throw;
    }
    registry.Insert(std::move(object));
    OwningHandle owning;
    owning.m_handle = Handle<T>(&registry, id);
    return owning;
  }

  void Reset() {
    const Handle<T> handle = std::exchange(m_handle, {});
    if (handle.m_registry != nullptr) {
      handle.m_registry->Destroy(handle.m_id);
    }
  }

  T &Get(const std::source_location &location =
             std::source_location::current()) {
    return m_handle.Get(location);
  }
  const T &Get(const std::source_location &location =
                   std::source_location::current()) const {
    return m_handle.Get(location);
  }
  T *operator->() { return &Get(); }
  const T *operator->() const { return &Get(); }
  T &operator*() { return Get(); }
  const T &operator*() const { return Get(); }

  Handle<T> GetHandle() { return m_handle; }
  Handle<const T> GetHandle() const { return m_handle; }
  bool IsValid() const { return m_handle.IsValid(); }
  explicit operator bool() const { return IsValid(); }

private:
  template <typename> friend class OwningHandle;

  Handle<T> m_handle;
};
} // namespace zorynth

#endif // __HANDLE
