#include "assets/Animation.h"
#include "core/FieldVisitor.h"

namespace {
constexpr zorynth::EnumName<zorynth::AnimationMode> ModeNames[] = {
    {"once", zorynth::AnimationMode::Once},
    {"loop", zorynth::AnimationMode::Loop},
    {"ping_pong", zorynth::AnimationMode::PingPong},
};
} // namespace

void zorynth::Animation::Describe(FieldVisitor &visitor) {
  visitor.Field("texture", Texture);
  visitor.Field("frame_size", FrameSize);
  visitor.Field("first_cell", FirstCell);
  visitor.Field("frame_count", FrameCount);
  visitor.Field("frame_duration", FrameDuration);
  visitor.Field("frame_durations", FrameDurations);
  visitor.Field("mode", Mode, ModeNames);
}
