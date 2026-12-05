#ifndef __PHYSICS_TYPES
#define __PHYSICS_TYPES

#include "core/EnumName.h"
#include "physics/CollisionChannel.h"
#include "physics/Geometry.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <limits>

namespace zorynth::physics {
struct BodyId {
  static constexpr std::uint32_t InvalidIndex =
      std::numeric_limits<std::uint32_t>::max();

  std::uint32_t Index = InvalidIndex;
  std::uint32_t Generation = 0;

  bool operator==(const BodyId &) const = default;
};

enum class Mobility : std::uint8_t { Static, Movable };

inline constexpr EnumName<Mobility> MobilityNames[] = {
    {"static", Mobility::Static},
    {"movable", Mobility::Movable},
};

struct BodyDesc {
  Shape LocalShape{};
  Mobility BodyMobility = Mobility::Movable;
  bool IsTrigger = false;
  bool IsEnabled = true;
  bool IsBullet = false;
  bool GenerateOverlapEvents = false;
  bool GenerateStayEvents = false;
  CollisionProfile Profile = profile::StaticWorld();
  float Weight = 1.f;
  sf::Vector2f Position{};
  sf::Angle Rotation = sf::Angle::Zero;
  std::uint64_t UserData = 0;
};

enum class ContactEventType : std::uint8_t {
  HitBegin,
  HitEnd,
  OverlapBegin,
  OverlapStay,
  OverlapEnd,
  Sleep,
  Wake,
};

// Un événement par paire, normale de A vers B. Pour Sleep / Wake seul A est
// renseigné.
struct ContactEvent {
  ContactEventType Type = ContactEventType::HitBegin;
  BodyId BodyA{};
  BodyId BodyB{};
  std::uint64_t UserDataA = 0;
  std::uint64_t UserDataB = 0;
  sf::Vector2f Normal{};
  float Depth = 0.f;
  sf::Vector2f Point{};
  sf::Vector2f RelativeVelocity{};
};

struct QueryFilter {
  std::uint32_t ChannelMask = AllChannelsMask;
  bool IncludeTriggers = true;
  bool IncludeSleeping = false;
  BodyId IgnoredBody{};
};

struct RaycastHit {
  BodyId Body{};
  std::uint64_t UserData = 0;
  sf::Vector2f Point{};
  sf::Vector2f Normal{};
  float Distance = 0.f;
};

struct OverlapHit {
  BodyId Body{};
  std::uint64_t UserData = 0;
};

struct Settings {
  float FixedDelta = 1.f / 60.f;
  int MaxSubSteps = 4;
  float CellSize = 128.f;
  int SolverIterations = 3;
  float Slop = 0.5f;
  float WakeMargin = 64.f;
  float SleepMargin = 192.f;
  int MaxBulletSubSteps = 16;
};

struct Stats {
  int StaticBodyCount = 0;
  int AwakeMovableCount = 0;
  int SleepingMovableCount = 0;
  int CandidatePairCount = 0;
  int ContactCount = 0;
  int EventCount = 0;
  int LastSubStepCount = 0;
  float LastStepMilliseconds = 0.f;
};
} // namespace zorynth::physics

#endif // __PHYSICS_TYPES
