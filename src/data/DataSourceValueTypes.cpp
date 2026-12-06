#include "assets/Animation.h"
#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "assets/TextureAsset.h"
#include "assets/UIAsset.h"
#include "data/DataSourceValueType.h"
#include <string>

namespace {
const zorynth::DataSourceValueTypeRegistration<float>
    FloatRegistration("float");
const zorynth::DataSourceValueTypeRegistration<int> IntRegistration("int");
const zorynth::DataSourceValueTypeRegistration<bool> BoolRegistration("bool");
const zorynth::DataSourceValueTypeRegistration<std::string>
    StringRegistration("string");
const zorynth::DataSourceValueTypeRegistration<
    zorynth::AssetHandle<zorynth::TextureAsset>>
    TextureRegistration("texture");
const zorynth::DataSourceValueTypeRegistration<
    zorynth::AssetHandle<zorynth::FontAsset>>
    FontRegistration("font");
const zorynth::DataSourceValueTypeRegistration<
    zorynth::AssetHandle<zorynth::AnimationAsset>>
    AnimationRegistration("animation");
const zorynth::DataSourceValueTypeRegistration<
    zorynth::AssetHandle<zorynth::UIAsset>>
    UIRegistration("ui");
} // namespace
