#include "data/DataSourceFilter.h"

namespace {
DATA_SOURCE_FILTER("not", Negate, bool, const bool &value) { return !value; }
} // namespace
