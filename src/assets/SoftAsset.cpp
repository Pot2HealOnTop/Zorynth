#include "assets/SoftAsset.h"
#include "assets/TextureAsset.h"
#include "generated/AssetCatalog.h"
#include <concepts>
#include <cstdint>
#include <type_traits>

namespace {
using zorynth::Asset;
using zorynth::AssetHandle;
using zorynth::AssetKey;
using zorynth::SoftAsset;
using zorynth::TextureAsset;
namespace catalog = zorynth::catalog;

using SoftTexture = SoftAsset<TextureAsset>;

constexpr SoftTexture IconSheet = catalog::TexturesIconSheetTexture.GetKey();
static_assert(IconSheet.GetKey() == catalog::TexturesIconSheetTexture.GetKey());
static_assert(!IconSheet.IsNull());
static_assert(SoftTexture().IsNull());
static_assert(IconSheet ==
              SoftTexture(catalog::TexturesIconSheetTexture.GetKey()));
static_assert(IconSheet != SoftTexture());

static_assert(sizeof(SoftTexture) == sizeof(std::uint64_t));
static_assert(std::is_trivially_copyable_v<SoftTexture>);

static_assert(std::is_convertible_v<AssetHandle<TextureAsset>, SoftTexture>);
static_assert(!std::is_convertible_v<SoftTexture, AssetHandle<TextureAsset>>);
static_assert(!std::is_constructible_v<SoftAsset<Asset>, AssetHandle<TextureAsset>>);
static_assert(!std::is_constructible_v<SoftTexture, AssetKey<Asset>>);
static_assert(!std::equality_comparable_with<SoftTexture, SoftAsset<Asset>>);
} // namespace
