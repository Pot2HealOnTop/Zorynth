#include "assets/AssetKey.h"
#include <concepts>
#include <cstdint>
#include <type_traits>

// Tests à la compilation : ce fichier ne génère aucun code.
namespace {
using zorynth::AssetKey;
using zorynth::HashFnv1a;
using zorynth::IsCanonicalAssetPath;

struct AssetA;
struct AssetB;
using KeyA = AssetKey<AssetA>;
using KeyB = AssetKey<AssetB>;

// Vecteurs de référence FNV-1a 64 bits
static_assert(HashFnv1a("") == 0xcbf29ce484222325);
static_assert(HashFnv1a("a") == 0xaf63dc4c8601ec8c);
static_assert(HashFnv1a("foobar") == 0x85944171f73967e8);

// Key
static_assert(KeyA("assets/wizard.png").GetValue() == 0x7f9c019727336fbb);
static_assert(KeyA("assets/wizard.png") == KeyA("assets/wizard.png"));
static_assert(KeyA("assets/wizard.png") != KeyA("assets/goblin.png"));
static_assert(!KeyA("assets/wizard.png").IsNull());
static_assert(KeyA().IsNull());
static_assert(sizeof(KeyA) == sizeof(std::uint64_t));
static_assert(std::is_trivially_copyable_v<KeyA>);

// Deux types de keys ne se mélangent pas
static_assert(!std::equality_comparable_with<KeyA, KeyB>);
static_assert(!std::is_constructible_v<KeyA, KeyB>);

// Paths acceptés
static_assert(IsCanonicalAssetPath("wizard.png"));
static_assert(IsCanonicalAssetPath("assets/texture/wizard_walk-2.png"));
static_assert(IsCanonicalAssetPath("assets/.hidden"));

// Paths refusés
static_assert(!IsCanonicalAssetPath(""));
static_assert(!IsCanonicalAssetPath("assets/Wizard.png"));
static_assert(!IsCanonicalAssetPath("assets\\wizard.png"));
static_assert(!IsCanonicalAssetPath("/assets/wizard.png"));
static_assert(!IsCanonicalAssetPath("c:/assets/wizard.png"));
static_assert(!IsCanonicalAssetPath("assets//wizard.png"));
static_assert(!IsCanonicalAssetPath("assets/"));
static_assert(!IsCanonicalAssetPath("./assets/wizard.png"));
static_assert(!IsCanonicalAssetPath("assets/../wizard.png"));
static_assert(!IsCanonicalAssetPath("assets/my wizard.png"));
} // namespace
