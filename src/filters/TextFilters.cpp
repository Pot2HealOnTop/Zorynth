#include "data/DataSourceFilter.h"
#include <cmath>
#include <string>

namespace {
constexpr float PercentScale = 100.f;

DATA_SOURCE_FILTER("rounded", FormatRounded, std::string, const float &value) {
  return std::to_string(std::lround(value));
}

DATA_SOURCE_FILTER("percent", FormatPercent, std::string, const float &ratio) {
  return std::to_string(std::lround(ratio * PercentScale)) + "%";
}
} // namespace
