#ifndef __DATA_SOURCE_HANDLE
#define __DATA_SOURCE_HANDLE

#include "core/Fatal.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/ValueDataSource.h"
#include <utility>

namespace zorynth {
class DataSourceRegistry;
template <typename T> class DataSourceHandle;

class DataSourceAccess {
public:
  DataSourceAccess() = default;
  DataSourceAccess(const DataSourceAccess &other) : m_source(other.m_source) {
    AddUse();
  }
  DataSourceAccess(DataSourceAccess &&other) noexcept
      : m_source(std::exchange(other.m_source, nullptr)) {}
  DataSourceAccess &operator=(DataSourceAccess other) noexcept {
    std::swap(m_source, other.m_source);
    return *this;
  }
  ~DataSourceAccess() { Reset(); }

  void Reset() {
    DataSourceBase *source = std::exchange(m_source, nullptr);
    if (source != nullptr) {
      source->RemoveUse();
    }
  }

  bool IsValid() const { return m_source != nullptr; }
  explicit operator bool() const { return IsValid(); }

  template <typename T> DataSourceHandle<T> As() const;

  DataSourceBase &GetSource() const {
    if (m_source == nullptr) {
      Fatal("DataSourceAccess::GetSource: empty data source access");
    }
    return *m_source;
  }

protected:
  explicit DataSourceAccess(DataSourceBase &source) : m_source(&source) {
    AddUse();
  }

private:
  friend class DataSourceRegistry;

  void AddUse() const {
    if (m_source != nullptr) {
      m_source->AddUse();
    }
  }

  DataSourceBase *m_source = nullptr;
};

template <typename T> class DataSourceHandle : public DataSourceAccess {
public:
  DataSourceHandle() = default;

  DataSource<T> &Get() const {
    return static_cast<DataSource<T> &>(GetSource());
  }
  DataSource<T> *operator->() const { return &Get(); }

private:
  friend class DataSourceRegistry;
  friend class DataSourceAccess;

  explicit DataSourceHandle(DataSource<T> &source) : DataSourceAccess(source) {}
};

template <typename T> DataSourceHandle<T> DataSourceAccess::As() const {
  DataSourceBase &source = GetSource();
  if (source.GetValueType() != GetDataSourceTypeId<T>()) {
    Fatal("DataSourceAccess::As: source holds another value type");
  }
  return DataSourceHandle<T>(static_cast<DataSource<T> &>(source));
}

template <typename T> class ValueDataSourceHandle : public DataSourceAccess {
public:
  ValueDataSourceHandle() = default;

  ValueDataSource<T> &Get() const {
    return static_cast<ValueDataSource<T> &>(GetSource());
  }
  ValueDataSource<T> *operator->() const { return &Get(); }

private:
  friend class DataSourceRegistry;

  explicit ValueDataSourceHandle(ValueDataSource<T> &source)
      : DataSourceAccess(source) {}
};
} // namespace zorynth

#endif // __DATA_SOURCE_HANDLE
