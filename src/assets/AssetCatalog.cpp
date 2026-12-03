#include "assets/AssetCatalog.h"
#include <type_traits>

namespace {
using zorynth::AssetDeclaration;
using zorynth::AssetKey;
using zorynth::AssetTag;
using zorynth::HasUniqueDeclarations;
using zorynth::IsValidAssetName;
using zorynth::MaxAssetTags;
using zorynth::TextureAsset;
using zorynth::ToMask;
namespace catalog = zorynth::catalog;

static_assert(HasUniqueDeclarations<TextureAsset>(catalog::Textures),
              "catalog: duplicate texture path, name or key");

static_assert(catalog::WizardTexture.GetPath() == "assets/wizard.png");
static_assert(catalog::WizardTexture.GetName() == "wizard");
static_assert(catalog::WizardTexture.GetKey() ==
              AssetKey<TextureAsset>("assets/wizard.png"));
static_assert(catalog::WizardTexture.GetKey().GetValue() ==
              0x7f9c019727336fbb);
static_assert(catalog::WizardTexture.HasTag(AssetTag::Character));
static_assert(std::is_same_v<decltype(catalog::WizardTexture.GetKey()),
                             AssetKey<TextureAsset>>);

static_assert(ToMask(AssetTag::Character) == 1u);
static_assert(static_cast<int>(AssetTag::Character) < MaxAssetTags);

static_assert(IsValidAssetName("wizard_walk2"));
static_assert(!IsValidAssetName(""));
static_assert(!IsValidAssetName("Wizard"));
static_assert(!IsValidAssetName("wizard walk"));
static_assert(!IsValidAssetName("wizard-walk"));

struct TestAsset;
constexpr AssetDeclaration<TestAsset> First{"assets/a.png", "a"};
constexpr AssetDeclaration<TestAsset> Second{"assets/b.png", "b"};
constexpr AssetDeclaration<TestAsset> SamePath{"assets/a.png", "c"};
constexpr AssetDeclaration<TestAsset> SameName{"assets/c.png", "a"};
constexpr const AssetDeclaration<TestAsset> *Unique[] = {&First, &Second};
constexpr const AssetDeclaration<TestAsset> *PathTwice[] = {&First,
                                                            &SamePath};
constexpr const AssetDeclaration<TestAsset> *NameTwice[] = {&First,
                                                            &SameName};
static_assert(HasUniqueDeclarations<TestAsset>(Unique));
static_assert(!HasUniqueDeclarations<TestAsset>(PathTwice));
static_assert(!HasUniqueDeclarations<TestAsset>(NameTwice));
static_assert(First.GetTags() == 0);
} // namespace
