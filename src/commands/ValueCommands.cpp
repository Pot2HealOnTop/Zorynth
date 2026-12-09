#include "data/ValueDataSource.h"
#include "ui/UICommand.h"

namespace {
UI_COMMAND("add", Add, zorynth::ValueDataSource<float> &target,
           const float &amount) {
  target.Set(target.GetValue() + amount);
}

UI_COMMAND("add_clamped", AddClamped, zorynth::ValueDataSource<float> &target,
           const float &amount, const float &minimum, const float &maximum) {
  const float value = target.GetValue() + amount;
  target.Set(value < minimum ? minimum : (value > maximum ? maximum : value));
}

UI_COMMAND("set_int", SetInt, zorynth::ValueDataSource<int> &target,
           const int &value) {
  target.Set(value);
}
} // namespace
