#include "assets/CameraShake.h"
#include "core/FieldVisitor.h"

void zorynth::CameraShake::Describe(FieldVisitor &visitor) {
  visitor.Field("zoom", Zoom);
  visitor.Field("amplitude", Amplitude);
  visitor.Field("frequency", Frequency);
  visitor.Field("duration", Duration);
}
