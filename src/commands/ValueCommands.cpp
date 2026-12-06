#include "data/ValueDataSource.h"
#include "ui/UICommand.h"

namespace {
void Add(zorynth::ValueDataSource<float> &target, const float &amount) {
  target.Set(target.GetValue() + amount);
}

void AddClamped(zorynth::ValueDataSource<float> &target, const float &amount,
                const float &minimum, const float &maximum) {
  const float value = target.GetValue() + amount;
  target.Set(value < minimum ? minimum : (value > maximum ? maximum : value));
}

const zorynth::UICommandRegistration AddRegistration("add", Add);
const zorynth::UICommandRegistration AddClampedRegistration("add_clamped",
                                                            AddClamped);
} // namespace
