#ifndef __DATA_SOURCE_BASE
#define __DATA_SOURCE_BASE

namespace zorynth {
class IDataSourceListener;
class DataSourceAccess;
template <typename T> class DataSource;

using DataSourceTypeId = const void *;

template <typename T> struct DataSourceTypeTag {
  static constexpr char Value = 0;
};

template <typename T> constexpr DataSourceTypeId GetDataSourceTypeId() {
  return &DataSourceTypeTag<T>::Value;
}

class DataSourceBase {
public:
  static constexpr int MaxListeners = 16;

  DataSourceBase(const DataSourceBase &) = delete;
  DataSourceBase &operator=(const DataSourceBase &) = delete;
  DataSourceBase(DataSourceBase &&) = delete;
  DataSourceBase &operator=(DataSourceBase &&) = delete;
  virtual ~DataSourceBase();

  void Subscribe(IDataSourceListener &listener);
  void Unsubscribe(IDataSourceListener &listener);
  bool IsSubscribed(const IDataSourceListener &listener) const;

  DataSourceTypeId GetValueType() const { return m_valueType; }
  int GetListenerCount() const { return m_listenerCount; }
  int GetUseCount() const { return m_useCount; }
  bool IsUsed() const { return m_useCount > 0; }

protected:
  void Notify();

private:
  template <typename T> friend class DataSource;
  friend class DataSourceAccess;

  explicit DataSourceBase(DataSourceTypeId valueType);
  int FindListener(const IDataSourceListener &listener) const;
  void AddUse() { m_useCount++; }
  void RemoveUse();

  DataSourceTypeId m_valueType = nullptr;
  IDataSourceListener *m_listeners[MaxListeners]{};
  int m_listenerCount = 0;
  int m_useCount = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCE_BASE
