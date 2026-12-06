#ifndef __FILTERED_DATA_SOURCE_KEY
#define __FILTERED_DATA_SOURCE_KEY

#include "data/DataSourceKey.h"
#include <string_view>
#include <tuple>

namespace zorynth {
template <typename TResult, typename... TParams> class FilteredDataSourceKey {
public:
  using Filter = TResult (*)(const TParams &...);

  consteval FilteredDataSourceKey(std::string_view name, Filter filter,
                                  DataSourceKey<TParams>... params)
      : m_key(name), m_filter(filter), m_params(params...) {
    if (filter == nullptr) {
      throw "FilteredDataSourceKey: filter is null";
    }
  }

  constexpr DataSourceKey<TResult> GetKey() const { return m_key; }
  constexpr Filter GetFilter() const { return m_filter; }
  constexpr const std::tuple<DataSourceKey<TParams>...> &GetParams() const {
    return m_params;
  }

private:
  DataSourceKey<TResult> m_key;
  Filter m_filter;
  std::tuple<DataSourceKey<TParams>...> m_params;
};
} // namespace zorynth

#endif // __FILTERED_DATA_SOURCE_KEY
