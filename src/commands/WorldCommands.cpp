#include "core/GlobalCommand.h"
#include "core/World.h"

namespace {
GLOBAL_COMMAND("pause_world", PauseWorld,
               const zorynth::CommandContext &context) {
  context.CurrentWorld.SetPaused(true);
}

GLOBAL_COMMAND("resume_world", ResumeWorld,
               const zorynth::CommandContext &context) {
  context.CurrentWorld.SetPaused(false);
}
} // namespace
