#ifndef __IDATA_SOURCE_LISTENER
#define __IDATA_SOURCE_LISTENER

namespace zorynth {
class DataSourceBase;

class IDataSourceListener {
public:
  IDataSourceListener() = default;
  IDataSourceListener(const IDataSourceListener &) = delete;
  IDataSourceListener &operator=(const IDataSourceListener &) = delete;
  IDataSourceListener(IDataSourceListener &&) = delete;
  IDataSourceListener &operator=(IDataSourceListener &&) = delete;
  virtual ~IDataSourceListener();

  virtual void OnDataSourceChanged(const DataSourceBase &source) = 0;

  int GetSubscriptionCount() const { return m_subscriptionCount; }

private:
  friend class DataSourceBase;

  int m_subscriptionCount = 0;
};
} // namespace zorynth

#endif // __IDATA_SOURCE_LISTENER
