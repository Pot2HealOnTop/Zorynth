#ifndef __DATA_SOURCE_BINDING
#define __DATA_SOURCE_BINDING

#include "core/Fatal.h"
#include "data/DataSource.h"
#include "data/DataSourceHandle.h"
#include "data/IDataSourceListener.h"

namespace zorynth {
template <typename T>
class DataSourceBinding final : public IDataSourceListener {
public:
  DataSourceBinding() = default;
  ~DataSourceBinding() override { Unbind(); }

  void Bind(const DataSourceHandle<T> &access) {
    const DataSourceHandle<T> keptAccess = access;
    Bind(keptAccess.Get());
    m_access = keptAccess;
  }

  void Bind(DataSource<T> &source) {
    Unbind();
    m_source = &source;
    m_source->Subscribe(*this);
    m_hasChanged = true;
  }

  void Unbind() {
    if (m_source != nullptr) {
      m_source->Unsubscribe(*this);
    }
    m_source = nullptr;
    m_access.Reset();
    m_hasChanged = false;
  }

  bool IsBound() const { return m_source != nullptr; }
  const T &GetValue() const {
    if (m_source == nullptr) {
      Fatal("DataSourceBinding::GetValue: binding is not bound");
    }
    return m_source->GetValue();
  }

  bool ConsumeChange() {
    const bool hasChanged = m_hasChanged;
    m_hasChanged = false;
    return hasChanged && IsBound();
  }

  void OnDataSourceChanged(const DataSourceBase &) override {
    m_hasChanged = true;
  }

private:
  DataSource<T> *m_source = nullptr;
  DataSourceHandle<T> m_access;
  bool m_hasChanged = false;
};
} // namespace zorynth

#endif // __DATA_SOURCE_BINDING
