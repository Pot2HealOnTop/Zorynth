#include "assets/Animation.h"
#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "assets/SceneAsset.h"
#include "assets/SoftAsset.h"
#include "assets/TextureAsset.h"
#include "assets/UIAsset.h"
#include "data/DataSourceValueType.h"
#include <SFML/Graphics/Rect.hpp>
#include <string>

REGISTER_DATA_SOURCE_VALUE_TYPE(float, float);
REGISTER_DATA_SOURCE_VALUE_TYPE(int, int);
REGISTER_DATA_SOURCE_VALUE_TYPE(bool, bool);
REGISTER_DATA_SOURCE_VALUE_TYPE(string, std::string);
REGISTER_DATA_SOURCE_VALUE_TYPE(rect, sf::IntRect);
REGISTER_DATA_SOURCE_VALUE_TYPE(texture,
                                zorynth::AssetHandle<zorynth::TextureAsset>);
REGISTER_DATA_SOURCE_VALUE_TYPE(font, zorynth::AssetHandle<zorynth::FontAsset>);
REGISTER_DATA_SOURCE_VALUE_TYPE(animation,
                                zorynth::AssetHandle<zorynth::AnimationAsset>);
REGISTER_DATA_SOURCE_VALUE_TYPE(ui, zorynth::AssetHandle<zorynth::UIAsset>);
REGISTER_DATA_SOURCE_VALUE_TYPE(scene, zorynth::SoftAsset<zorynth::SceneAsset>);
