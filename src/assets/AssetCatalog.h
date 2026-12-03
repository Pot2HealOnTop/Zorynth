#ifndef __ASSET_CATALOG
#define __ASSET_CATALOG

#include "assets/AssetDeclaration.h"

namespace zorynth {
class TextureAsset;

namespace catalog {
inline constexpr AssetDeclaration<TextureAsset> WizardTexture{
    "assets/wizard.png", "wizard", ToMask(AssetTag::Character)};

inline constexpr const AssetDeclaration<TextureAsset> *Textures[] = {
    &WizardTexture,
};
} // namespace catalog
} // namespace zorynth

#endif // __ASSET_CATALOG
