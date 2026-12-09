#include "assets/AssetHandle.h"
#include "assets/UIAsset.h"
#include "core/Fatal.h"
#include "core/GlobalCommand.h"
#include "ui/UIRoot.h"

namespace {
GLOBAL_COMMAND("open_screen", OpenScreen,
               const zorynth::CommandContext &context,
               const zorynth::AssetHandle<zorynth::UIAsset> &layout) {
  if (!layout.IsValid()) {
    zorynth::Fatal("open_screen: no UI asset to open");
  }
  context.UI.OpenScreen(*layout);
}
} // namespace
