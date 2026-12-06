#ifndef __FILTERED_DATA_SOURCE
#define __FILTERED_DATA_SOURCE

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "data/IDataSourceListener.h"
#include <cstddef>
#include <tuple>
#include <utility>

namespace zorynth {
template <typename TResult, typename... TParams>
class FilteredDataSource final : public DataSource<TResult>,
                                 private IDataSourceListener {
public:
  using Filter = TResult (*)(const TParams &...);

  FilteredDataSource(Filter filter, DataSource<TParams> &...params)
      : m_filter(filter), m_params(&params...) {
    Start();
  }

  FilteredDataSource(Filter filter, DataSourceHandle<TParams>... accesses)
      : m_filter(filter), m_params(&accesses.Get()...),
        m_accesses(std::move(accesses)...) {
    Start();
  }

  ~FilteredDataSource() override { UnsubscribeAll(Indices{}); }

  const TResult &GetValue() const override { return m_value; }

private:
  using Indices = std::index_sequence_for<TParams...>;

  void Start() {
    SubscribeAll(Indices{});
    m_value = Compute(Indices{});
  }

  template <std::size_t... Index>
  void SubscribeAll(std::index_sequence<Index...>) {
    (SubscribeTo(*std::get<Index>(m_params)), ...);
  }

  template <std::size_t... Index>
  void UnsubscribeAll(std::index_sequence<Index...>) {
    (UnsubscribeFrom(*std::get<Index>(m_params)), ...);
  }

  template <std::size_t... Index>
  TResult Compute(std::index_sequence<Index...>) const {
    return m_filter(std::get<Index>(m_params)->GetValue()...);
  }

  void SubscribeTo(DataSourceBase &param) {
    if (!param.IsSubscribed(*this)) {
      param.Subscribe(*this);
    }
  }

  void UnsubscribeFrom(DataSourceBase &param) {
    if (param.IsSubscribed(*this)) {
      param.Unsubscribe(*this);
    }
  }

  void OnDataSourceChanged(const DataSourceBase &) override {
    const TResult value = Compute(Indices{});
    if (value == m_value) {
      return;
    }
    m_value = value;
    this->Notify();
  }

  Filter m_filter;
  std::tuple<DataSource<TParams> *...> m_params;
  std::tuple<DataSourceHandle<TParams>...> m_accesses;
  TResult m_value{};
};
} // namespace zorynth

#endif // __FILTERED_DATA_SOURCE
