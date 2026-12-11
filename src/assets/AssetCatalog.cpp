#include "assets/Animation.h"
#include "assets/CameraShake.h"
#include "assets/EntityWave.h"
#include "assets/Skill.h"
#include "assets/ParticleEffect.h"
#include "assets/SkillPool.h"
#include "assets/TextScroll.h"
#include "generated/AssetCatalog.h"

namespace {
using zorynth::AnimationAsset;
using zorynth::AssetDeclaration;
using zorynth::CameraShakeAsset;
using zorynth::EntityAsset;
using zorynth::EntityWaveAsset;
using zorynth::FontAsset;
using zorynth::HasUniqueDeclarations;
using zorynth::IsValidAssetName;
using zorynth::MusicAsset;
using zorynth::SceneAsset;
using zorynth::ShaderAsset;
using zorynth::SkillAsset;
using zorynth::ParticleEffectAsset;
using zorynth::SkillPoolAsset;
using zorynth::SoundAsset;
using zorynth::TextScrollAsset;
using zorynth::TextureAsset;
namespace catalog = zorynth::catalog;

static_assert(HasUniqueDeclarations<TextureAsset>(catalog::Textures),
              "catalog: duplicate texture path, name or key");
static_assert(HasUniqueDeclarations<ShaderAsset>(catalog::Shaders),
              "catalog: duplicate shader path, name or key");
static_assert(HasUniqueDeclarations<FontAsset>(catalog::Fonts),
              "catalog: duplicate font path, name or key");
static_assert(HasUniqueDeclarations<SoundAsset>(catalog::Sounds),
              "catalog: duplicate sound path, name or key");
static_assert(HasUniqueDeclarations<MusicAsset>(catalog::Musics),
              "catalog: duplicate music path, name or key");
static_assert(HasUniqueDeclarations<EntityAsset>(catalog::Entities),
              "catalog: duplicate entity path, name or key");
static_assert(HasUniqueDeclarations<SceneAsset>(catalog::Scenes),
              "catalog: duplicate scene path, name or key");
static_assert(HasUniqueDeclarations<AnimationAsset>(catalog::Animations),
              "catalog: duplicate animation path, name or key");
static_assert(HasUniqueDeclarations<CameraShakeAsset>(catalog::CameraShakes),
              "catalog: duplicate camera shake path, name or key");
static_assert(HasUniqueDeclarations<EntityWaveAsset>(catalog::EntityWaves),
              "catalog: duplicate entity wave path, name or key");
static_assert(HasUniqueDeclarations<SkillAsset>(catalog::Skills),
              "catalog: duplicate skill path, name or key");
static_assert(
    HasUniqueDeclarations<ParticleEffectAsset>(catalog::ParticleEffects),
    "catalog: duplicate particle effect path, name or key");
static_assert(HasUniqueDeclarations<SkillPoolAsset>(catalog::SkillPools),
              "catalog: duplicate skill pool path, name or key");
static_assert(HasUniqueDeclarations<TextScrollAsset>(catalog::TextScrolls),
              "catalog: duplicate text scroll path, name or key");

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
