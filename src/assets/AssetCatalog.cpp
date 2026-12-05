#include "assets/Animation.h"
#include "entities/SwordStats.h"
#include "generated/AssetCatalog.h"

namespace {
using zorynth::AnimationAsset;
using zorynth::AssetDeclaration;
using zorynth::SwordStatsAsset;
using zorynth::EntityAsset;
using zorynth::HasUniqueDeclarations;
using zorynth::IsValidAssetName;
using zorynth::SceneAsset;
using zorynth::ShaderAsset;
using zorynth::TextureAsset;
namespace catalog = zorynth::catalog;

static_assert(HasUniqueDeclarations<TextureAsset>(catalog::Textures),
              "catalog: duplicate texture path, name or key");
static_assert(HasUniqueDeclarations<ShaderAsset>(catalog::Shaders),
              "catalog: duplicate shader path, name or key");
static_assert(HasUniqueDeclarations<EntityAsset>(catalog::Entities),
              "catalog: duplicate entity path, name or key");
static_assert(HasUniqueDeclarations<SceneAsset>(catalog::Scenes),
              "catalog: duplicate scene path, name or key");
static_assert(HasUniqueDeclarations<AnimationAsset>(catalog::Animations),
              "catalog: duplicate animation path, name or key");
static_assert(HasUniqueDeclarations<SwordStatsAsset>(catalog::SwordStats),
              "catalog: duplicate sword stats path, name or key");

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
