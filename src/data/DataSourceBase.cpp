#include "data/DataSourceBase.h"
#include "core/Fatal.h"
#include "data/IDataSourceListener.h"

zorynth::DataSourceBase::DataSourceBase(DataSourceTypeId valueType)
    : m_valueType(valueType) {}

zorynth::DataSourceBase::~DataSourceBase() {
  if (m_listenerCount > 0) {
    Fatal("DataSourceBase::~DataSourceBase: destroyed while listeners are "
          "still subscribed");
  }
}

void zorynth::DataSourceBase::Subscribe(IDataSourceListener &listener) {
  if (IsSubscribed(listener)) {
    Fatal("DataSourceBase::Subscribe: listener is already subscribed");
  }
  if (m_listenerCount >= MaxListeners) {
    Fatal("DataSourceBase::Subscribe: too many listeners");
  }
  m_listeners[m_listenerCount] = &listener;
  m_listenerCount++;
  listener.m_subscriptionCount++;
}

void zorynth::DataSourceBase::Unsubscribe(IDataSourceListener &listener) {
  const int listenerIndex = FindListener(listener);
  if (listenerIndex < 0) {
    Fatal("DataSourceBase::Unsubscribe: listener is not subscribed");
  }
  for (int index = listenerIndex; index < m_listenerCount - 1; index++) {
    m_listeners[index] = m_listeners[index + 1];
  }
  m_listenerCount--;
  m_listeners[m_listenerCount] = nullptr;
  listener.m_subscriptionCount--;
}

void zorynth::DataSourceBase::RemoveUse() {
  if (m_useCount <= 0) {
    Fatal("DataSourceBase::RemoveUse: source has no use to remove");
  }
  m_useCount--;
}

bool zorynth::DataSourceBase::IsSubscribed(
    const IDataSourceListener &listener) const {
  return FindListener(listener) >= 0;
}

void zorynth::DataSourceBase::Notify() {
  IDataSourceListener *listenersToNotify[MaxListeners]{};
  const int listenersToNotifyCount = m_listenerCount;
  for (int index = 0; index < listenersToNotifyCount; index++) {
    listenersToNotify[index] = m_listeners[index];
  }
  for (int index = 0; index < listenersToNotifyCount; index++) {
    IDataSourceListener &listener = *listenersToNotify[index];
    if (IsSubscribed(listener)) {
      listener.OnDataSourceChanged(*this);
    }
  }
}

int zorynth::DataSourceBase::FindListener(
    const IDataSourceListener &listener) const {
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == &listener) {
      return index;
    }
  }
  return -1;
}
