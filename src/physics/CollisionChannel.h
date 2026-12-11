#ifndef __COLLISION_CHANNEL
#define __COLLISION_CHANNEL

#include "core/EnumName.h"
#include <cstdint>

namespace zorynth::physics {
constexpr int MaxChannels = 16;
constexpr std::uint32_t AllChannelsMask = 0xFFFFu;

enum class CollisionChannel : std::uint8_t {
  World,
  Player,
  Enemy,
  PlayerProjectile,
  EnemyProjectile,
  Pickup,
  Boss,
};

inline constexpr EnumName<CollisionChannel> CollisionChannelNames[] = {
    {"world", CollisionChannel::World},
    {"player", CollisionChannel::Player},
    {"enemy", CollisionChannel::Enemy},
    {"player_projectile", CollisionChannel::PlayerProjectile},
    {"enemy_projectile", CollisionChannel::EnemyProjectile},
    {"pickup", CollisionChannel::Pickup},
    {"boss", CollisionChannel::Boss},
};

// L'ordre compte : la réponse d'une paire est le minimum des deux réponses.
enum class CollisionResponse : std::uint8_t { Ignore, Overlap, Block };

struct CollisionResponses {
  CollisionResponse ByChannel[MaxChannels]{};
};

struct CollisionProfile {
  CollisionChannel Channel = CollisionChannel::World;
  CollisionResponses Responses{};
};

inline int ToIndex(CollisionChannel channel) {
  return static_cast<int>(channel);
}

inline std::uint32_t ToMask(CollisionChannel channel) {
  return 1u << ToIndex(channel);
}

inline CollisionResponses MakeResponses(CollisionResponse response) {
  CollisionResponses responses{};
  for (int index = 0; index < MaxChannels; index++) {
    responses.ByChannel[index] = response;
  }
  return responses;
}

inline void SetResponse(CollisionResponses &responses,
                        CollisionChannel channel, CollisionResponse response) {
  responses.ByChannel[ToIndex(channel)] = response;
}

inline CollisionResponse GetResponse(const CollisionResponses &responses,
                                     CollisionChannel channel) {
  return responses.ByChannel[ToIndex(channel)];
}

inline CollisionResponse MinResponse(CollisionResponse first,
                                     CollisionResponse second) {
  return first < second ? first : second;
}

inline CollisionResponse
EvaluateResponse(CollisionChannel channelA, const CollisionResponses &responsesA,
                 bool isTriggerA, CollisionChannel channelB,
                 const CollisionResponses &responsesB, bool isTriggerB) {
  const CollisionResponse response =
      MinResponse(GetResponse(responsesA, channelB),
                  GetResponse(responsesB, channelA));
  if (response == CollisionResponse::Block && (isTriggerA || isTriggerB)) {
    return CollisionResponse::Overlap;
  }
  return response;
}

namespace profile {
inline CollisionProfile Make(CollisionChannel channel,
                             CollisionResponse world, CollisionResponse player,
                             CollisionResponse enemy,
                             CollisionResponse playerProjectile,
                             CollisionResponse enemyProjectile,
                             CollisionResponse pickup) {
  CollisionProfile profile{};
  profile.Channel = channel;
  profile.Responses = MakeResponses(CollisionResponse::Ignore);
  SetResponse(profile.Responses, CollisionChannel::World, world);
  SetResponse(profile.Responses, CollisionChannel::Player, player);
  SetResponse(profile.Responses, CollisionChannel::Enemy, enemy);
  SetResponse(profile.Responses, CollisionChannel::PlayerProjectile,
              playerProjectile);
  SetResponse(profile.Responses, CollisionChannel::EnemyProjectile,
              enemyProjectile);
  SetResponse(profile.Responses, CollisionChannel::Pickup, pickup);
  return profile;
}

constexpr CollisionResponse Ignore = CollisionResponse::Ignore;
constexpr CollisionResponse Overlap = CollisionResponse::Overlap;
constexpr CollisionResponse Block = CollisionResponse::Block;

inline CollisionProfile StaticWorld() {
  return Make(CollisionChannel::World, Ignore, Block, Block, Block, Block,
              Ignore);
}

inline CollisionProfile Player() {
  return Make(CollisionChannel::Player, Block, Ignore, Block, Ignore, Overlap,
              Overlap);
}

inline CollisionProfile Enemy() {
  return Make(CollisionChannel::Enemy, Block, Block, Block, Overlap, Ignore,
              Ignore);
}

inline CollisionProfile PlayerProjectile() {
  return Make(CollisionChannel::PlayerProjectile, Block, Ignore, Overlap,
              Ignore, Ignore, Ignore);
}

inline CollisionProfile EnemyProjectile() {
  return Make(CollisionChannel::EnemyProjectile, Block, Overlap, Ignore,
              Ignore, Ignore, Ignore);
}

inline CollisionProfile Pickup() {
  return Make(CollisionChannel::Pickup, Ignore, Overlap, Ignore, Ignore,
              Ignore, Ignore);
}

inline CollisionProfile Trigger() {
  return Make(CollisionChannel::World, Ignore, Overlap, Overlap, Ignore,
              Ignore, Ignore);
}
} // namespace profile
} // namespace zorynth::physics

#endif // __COLLISION_CHANNEL
