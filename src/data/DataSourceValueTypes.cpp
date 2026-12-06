#include "data/DataSourceValueType.h"
#include <string>

namespace {
const zorynth::DataSourceValueTypeRegistration<float>
    FloatRegistration("float");
const zorynth::DataSourceValueTypeRegistration<int> IntRegistration("int");
const zorynth::DataSourceValueTypeRegistration<bool> BoolRegistration("bool");
const zorynth::DataSourceValueTypeRegistration<std::string>
    StringRegistration("string");
} // namespace
