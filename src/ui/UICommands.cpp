#include "data/ValueDataSource.h"
#include "ui/UICommand.h"

namespace {
void Add(zorynth::ValueDataSource<float> &target, const float &amount) {
  target.Set(target.GetValue() + amount);
}

const zorynth::UICommandRegistration AddRegistration("add", Add);
} // namespace
