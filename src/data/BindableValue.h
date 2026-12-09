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
#include "data/DataSourceValueType.h"
#include "data/IDataSourceScope.h"
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace zorynth {
std::string FindBindingError(std::string_view sourceName,
                             std::string_view fieldName,
                             std::string_view filterName,
                             DataSourceTypeId valueType,
                             const IDataSourceScope *scope = nullptr);
std::string FindWritableSourceError(std::string_view sourceName,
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
    m_fieldName.clear();
    m_filterName.clear();
    m_hasEditorValue = false;
  }

  void SetSource(std::string_view sourceName, std::string_view fieldName,
                 std::string_view filterName) {
    m_sourceName = sourceName;
    m_fieldName = fieldName;
    m_filterName = filterName;
    m_hasEditorValue = false;
  }

  void SetEditorValue(const T &value) {
    m_editorValue = value;
    m_hasEditorValue = true;
  }
  bool HasEditorValue() const { return m_hasEditorValue; }

  bool HasSource() const { return !m_sourceName.empty(); }
  const std::string &GetSourceName() const { return m_sourceName; }
  const std::string &GetFieldName() const { return m_fieldName; }
  const std::string &GetFilterName() const { return m_filterName; }

  void Bind(DataSourceRegistry &registry, AssetManager &assets,
            const IDataSourceScope *scope = nullptr) {
    Unbind();
    if (!HasSource()) {
      BindOwned(std::make_unique<ConstantDataSource<T>>(m_value));
      return;
    }
    if (m_hasEditorValue && scope != nullptr && scope->IsEditTime()) {
      BindOwned(std::make_unique<ConstantDataSource<T>>(m_editorValue));
      return;
    }
    CheckBinding(scope);
    DataSourceBase *source = FindScopedSource(scope, m_sourceName);
    if (source == nullptr) {
      m_sourceAccess = registry.AcquireDeclared(m_sourceName);
      source = &m_sourceAccess.GetSource();
    }
    if (!m_fieldName.empty()) {
      m_fieldSource = DataSourceValueType::CreateAssetFieldSource(
          *source, m_fieldName, assets);
      source = m_fieldSource.get();
    }
    if (!m_filterName.empty()) {
      DataSourceBase *params[] = {source};
      BindOwned(DataSourceFilter::Find(m_filterName)->CreateSource(params, 1));
      return;
    }
    m_binding.Bind(static_cast<DataSource<T> &>(*source));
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
    m_fieldSource.reset();
    m_sourceAccess.Reset();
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
    const std::string error =
        FindBindingError(m_sourceName, m_fieldName, m_filterName,
                         GetDataSourceTypeId<T>(), scope);
    if (!error.empty()) {
      Fatal("BindableValue::Bind: " + error);
    }
  }

  T m_value{};
  T m_editorValue{};
  bool m_hasEditorValue = false;
  std::string m_sourceName;
  std::string m_fieldName;
  std::string m_filterName;
  DataSourceAccess m_sourceAccess;
  std::unique_ptr<DataSourceBase> m_fieldSource;
  std::unique_ptr<DataSourceBase> m_ownedSource;
  DataSourceBinding<T> m_binding;
};
} // namespace zorynth

#endif // __BINDABLE_VALUE
