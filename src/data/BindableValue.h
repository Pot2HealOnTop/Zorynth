#ifndef __BINDABLE_VALUE
#define __BINDABLE_VALUE

#include "core/Fatal.h"
#include "data/ConstantDataSource.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceBinding.h"
#include "data/DataSourceFilter.h"
#include "data/DataSourceHandle.h"
#include "data/DataSourceRegistry.h"
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace zorynth {
class IDataSourceScope;

std::string FindBindingError(std::string_view sourceName,
                             std::string_view filterName,
                             DataSourceTypeId valueType,
                             const IDataSourceScope *scope = nullptr);
DataSourceBase *FindScopedSource(const IDataSourceScope *scope,
                                 std::string_view sourceName);

template <typename T> class BindableValue {
public:
  BindableValue() = default;
  explicit BindableValue(const T &value) : m_value(value) {}
  BindableValue(const BindableValue &) = delete;
  BindableValue &operator=(const BindableValue &) = delete;
  BindableValue(BindableValue &&) = delete;
  BindableValue &operator=(BindableValue &&) = delete;
  ~BindableValue() { Unbind(); }

  void SetValue(const T &value) {
    m_value = value;
    m_sourceName.clear();
    m_filterName.clear();
  }

  void SetSource(std::string_view sourceName, std::string_view filterName) {
    m_sourceName = sourceName;
    m_filterName = filterName;
  }

  bool HasSource() const { return !m_sourceName.empty(); }
  const std::string &GetSourceName() const { return m_sourceName; }
  const std::string &GetFilterName() const { return m_filterName; }

  void Bind(DataSourceRegistry &registry,
            const IDataSourceScope *scope = nullptr) {
    Unbind();
    if (!HasSource()) {
      BindOwned(std::make_unique<ConstantDataSource<T>>(m_value));
      return;
    }
    CheckBinding(scope);
    DataSourceBase *local = FindScopedSource(scope, m_sourceName);
    if (m_filterName.empty()) {
      if (local != nullptr) {
        m_binding.Bind(static_cast<DataSource<T> &>(*local));
      } else {
        m_binding.Bind(registry.AcquireByName<T>(m_sourceName));
      }
      return;
    }
    if (local == nullptr) {
      m_paramAccess = registry.AcquireDeclared(m_sourceName);
      local = &m_paramAccess.GetSource();
    }
    DataSourceBase *params[] = {local};
    BindOwned(DataSourceFilter::Find(m_filterName)->CreateSource(params, 1));
  }

  void Bind(const DataSourceHandle<T> &access) {
    Unbind();
    m_binding.Bind(access);
  }

  void Bind(DataSource<T> &source) {
    Unbind();
    m_binding.Bind(source);
  }

  void Unbind() {
    m_binding.Unbind();
    m_ownedSource.reset();
    m_paramAccess.Reset();
  }

  bool IsBound() const { return m_binding.IsBound(); }
  bool ConsumeChange() { return m_binding.ConsumeChange(); }

  const T &GetValue() const {
    return m_binding.IsBound() ? m_binding.GetValue() : m_value;
  }

private:
  void BindOwned(std::unique_ptr<DataSourceBase> source) {
    m_ownedSource = std::move(source);
    m_binding.Bind(static_cast<DataSource<T> &>(*m_ownedSource));
  }

  void CheckBinding(const IDataSourceScope *scope) const {
    const std::string error = FindBindingError(m_sourceName, m_filterName,
                                               GetDataSourceTypeId<T>(), scope);
    if (!error.empty()) {
      Fatal("BindableValue::Bind: " + error);
    }
  }

  T m_value{};
  std::string m_sourceName;
  std::string m_filterName;
  DataSourceAccess m_paramAccess;
  std::unique_ptr<DataSourceBase> m_ownedSource;
  DataSourceBinding<T> m_binding;
};
} // namespace zorynth

#endif // __BINDABLE_VALUE
