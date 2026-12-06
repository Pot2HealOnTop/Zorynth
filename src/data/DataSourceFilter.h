#ifndef __DATA_SOURCE_FILTER
#define __DATA_SOURCE_FILTER

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "data/FilteredDataSource.h"
#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>

namespace zorynth {
class DataSourceFilter {
public:
  static constexpr int MaxParams = 4;

  DataSourceFilter(const DataSourceFilter &) = delete;
  DataSourceFilter &operator=(const DataSourceFilter &) = delete;
  DataSourceFilter(DataSourceFilter &&) = delete;
  DataSourceFilter &operator=(DataSourceFilter &&) = delete;

  std::string_view GetName() const { return m_name; }
  DataSourceTypeId GetResultType() const { return m_resultType; }
  int GetParamCount() const { return m_paramCount; }
  DataSourceTypeId GetParamType(int index) const;

  virtual std::unique_ptr<DataSourceBase>
  CreateSource(DataSourceBase *const *params, int paramCount) const = 0;
  virtual std::unique_ptr<DataSourceBase>
  CreateSource(const DataSourceAccess *params, int paramCount) const = 0;

  static const DataSourceFilter *Find(std::string_view name);
  static int GetCount();
  static const DataSourceFilter &Get(int index);

protected:
  DataSourceFilter(std::string_view name, DataSourceTypeId resultType,
                   const DataSourceTypeId *paramTypes, int paramCount);
  ~DataSourceFilter() = default;

  void CheckParams(DataSourceBase *const *params, int paramCount) const;
  void CheckParams(const DataSourceAccess *params, int paramCount) const;

private:
  std::string_view m_name;
  DataSourceTypeId m_resultType = nullptr;
  DataSourceTypeId m_paramTypes[MaxParams]{};
  int m_paramCount = 0;
};

template <typename TResult, typename... TParams>
class DataSourceFilterRegistration final : public DataSourceFilter {
  static_assert(sizeof...(TParams) > 0, "a filter needs at least one param");
  static_assert(sizeof...(TParams) <= MaxParams, "too many filter params");

public:
  using Filter = TResult (*)(const TParams &...);

  DataSourceFilterRegistration(std::string_view name, Filter filter)
      : DataSourceFilter(name, GetDataSourceTypeId<TResult>(), ParamTypes,
                         static_cast<int>(sizeof...(TParams))),
        m_filter(filter) {}

  std::unique_ptr<DataSourceBase> CreateSource(DataSourceBase *const *params,
                                               int paramCount) const override {
    CheckParams(params, paramCount);
    return CreateFiltered(params, std::index_sequence_for<TParams...>{});
  }

  std::unique_ptr<DataSourceBase> CreateSource(const DataSourceAccess *params,
                                               int paramCount) const override {
    CheckParams(params, paramCount);
    return CreateFiltered(params, std::index_sequence_for<TParams...>{});
  }

private:
  static constexpr DataSourceTypeId ParamTypes[] = {
      GetDataSourceTypeId<TParams>()...};

  template <std::size_t... Index>
  std::unique_ptr<DataSourceBase>
  CreateFiltered(DataSourceBase *const *params,
                 std::index_sequence<Index...>) const {
    return std::make_unique<FilteredDataSource<TResult, TParams...>>(
        m_filter, static_cast<DataSource<TParams> &>(*params[Index])...);
  }

  template <std::size_t... Index>
  std::unique_ptr<DataSourceBase>
  CreateFiltered(const DataSourceAccess *params,
                 std::index_sequence<Index...>) const {
    return std::make_unique<FilteredDataSource<TResult, TParams...>>(
        m_filter, params[Index].template As<TParams>()...);
  }

  Filter m_filter;
};
} // namespace zorynth

#define DATA_SOURCE_FILTER(name, function, result, ...)                        \
  result function(__VA_ARGS__);                                                \
  const zorynth::DataSourceFilterRegistration function##Registration(          \
      name, function);                                                         \
  result function(__VA_ARGS__)

#endif // __DATA_SOURCE_FILTER
