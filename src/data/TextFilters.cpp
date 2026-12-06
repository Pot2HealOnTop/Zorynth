#include "data/DataSourceFilter.h"
#include <cmath>
#include <string>

namespace {
constexpr float PercentScale = 100.f;

std::string FormatRounded(const float &value) {
  return std::to_string(std::lround(value));
}

std::string FormatPercent(const float &ratio) {
  return std::to_string(std::lround(ratio * PercentScale)) + "%";
}

const zorynth::DataSourceFilterRegistration RoundedRegistration("rounded",
                                                                FormatRounded);
const zorynth::DataSourceFilterRegistration PercentRegistration("percent",
                                                                FormatPercent);
} // namespace
