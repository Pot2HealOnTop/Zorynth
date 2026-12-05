#include "data/IDataSourceListener.h"
#include "core/Fatal.h"

zorynth::IDataSourceListener::~IDataSourceListener() {
  if (m_subscriptionCount > 0) {
    Fatal("IDataSourceListener::~IDataSourceListener: destroyed while still "
          "subscribed to a data source");
  }
}
