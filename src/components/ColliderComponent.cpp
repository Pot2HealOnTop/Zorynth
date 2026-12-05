#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

namespace {
std::uint32_t
MaskOfResponse(const zorynth::physics::CollisionResponses &responses,
               zorynth::physics::CollisionResponse response) {
  std::uint32_t mask = 0;
  for (int index = 0; index < zorynth::physics::MaxChannels; index++) {
    if (responses.ByChannel[index] == response) {
      mask |= 1u << index;
    }
  }
  return mask;
}

zorynth::physics::CollisionResponses
MakeResponsesFromMasks(std::uint32_t blockMask, std::uint32_t overlapMask) {
  using zorynth::physics::CollisionResponse;
  zorynth::physics::CollisionResponses responses =
      zorynth::physics::MakeResponses(CollisionResponse::Ignore);
  for (int index = 0; index < zorynth::physics::MaxChannels; index++) {
    const std::uint32_t bit = 1u << index;
    if ((blockMask & bit) != 0) {
      responses.ByChannel[index] = CollisionResponse::Block;
    } else if ((overlapMask & bit) != 0) {
      responses.ByChannel[index] = CollisionResponse::Overlap;
    }
  }
  return responses;
}
} // namespace

zorynth::ColliderComponent::ColliderComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ColliderComponent::Initialize(const GameContext &context) {
  context.Physics.Register(HandleOf(*this));
  Initialize_impl(context);
}

void zorynth::ColliderComponent::Update(const GameContext &) {}

void zorynth::ColliderComponent::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  context.Physics.Unregister(HandleOf(*this));
}

void zorynth::ColliderComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ColliderComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
  if (IsRegistered()) {
    PushPoseToBody();
  }
}

void zorynth::ColliderComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  sf::Vector2f offset = m_offset;
  visitor.Field("offset", offset);
  SetOffset(offset);
  physics::Mobility mobility = m_mobility;
  visitor.Field("mobility", mobility, physics::MobilityNames);
  SetMobility(mobility);
  bool isTrigger = m_isTrigger;
  visitor.Field("trigger", isTrigger);
  SetTrigger(isTrigger);
  DescribeProfile(visitor);
  float weight = m_weight;
  visitor.Field("weight", weight);
  SetWeight(weight);
  bool generateOverlapEvents = m_generateOverlapEvents;
  visitor.Field("generate_overlap_events", generateOverlapEvents);
  SetGenerateOverlapEvents(generateOverlapEvents);
  bool generateStayEvents = m_generateStayEvents;
  visitor.Field("generate_stay_events", generateStayEvents);
  SetGenerateStayEvents(generateStayEvents);
  bool isEnabled = m_isEnabled;
  visitor.Field("enabled", isEnabled);
  SetEnabled(isEnabled);
  bool isBullet = m_isBullet;
  visitor.Field("bullet", isBullet);
  SetBullet(isBullet);
}

void zorynth::ColliderComponent::DescribeProfile(FieldVisitor &visitor) {
  physics::CollisionProfile profile = m_profile;
  std::uint32_t blockMask =
      MaskOfResponse(profile.Responses, physics::CollisionResponse::Block);
  std::uint32_t overlapMask =
      MaskOfResponse(profile.Responses, physics::CollisionResponse::Overlap);
  visitor.Field("channel", profile.Channel, physics::CollisionChannelNames);
  visitor.Field("blocks", blockMask, physics::CollisionChannelNames);
  visitor.Field("overlaps", overlapMask, physics::CollisionChannelNames);
  if ((blockMask & overlapMask) != 0) {
    Fatal("ColliderComponent::DescribeProfile: a channel cannot be both "
          "blocked and overlapped");
  }
  profile.Responses = MakeResponsesFromMasks(blockMask, overlapMask);
  SetProfile(profile);
}

void zorynth::ColliderComponent::SetOffset(sf::Vector2f offset) {
  m_offset = offset;
  if (IsRegistered()) {
    PushPoseToBody();
  }
}

void zorynth::ColliderComponent::SetMobility(physics::Mobility mobility) {
  if (IsRegistered() && mobility != m_mobility) {
    Fatal("ColliderComponent::SetMobility: mobility is fixed once registered");
  }
  m_mobility = mobility;
}

void zorynth::ColliderComponent::SetTrigger(bool isTrigger) {
  m_isTrigger = isTrigger;
  if (IsRegistered()) {
    GetScene().SetTrigger(m_body, isTrigger);
  }
}

void zorynth::ColliderComponent::SetProfile(
    const physics::CollisionProfile &profile) {
  m_profile = profile;
  if (IsRegistered()) {
    GetScene().SetProfile(m_body, profile);
  }
}

void zorynth::ColliderComponent::SetChannel(physics::CollisionChannel channel) {
  m_profile.Channel = channel;
  if (IsRegistered()) {
    GetScene().SetChannel(m_body, channel);
  }
}

void zorynth::ColliderComponent::SetResponse(
    physics::CollisionChannel channel, physics::CollisionResponse response) {
  physics::SetResponse(m_profile.Responses, channel, response);
  if (IsRegistered()) {
    GetScene().SetResponse(m_body, channel, response);
  }
}

void zorynth::ColliderComponent::SetWeight(float weight) {
  if (weight <= 0.f) {
    Fatal("ColliderComponent::SetWeight: weight must be positive");
  }
  m_weight = weight;
  if (IsRegistered()) {
    GetScene().SetWeight(m_body, weight);
  }
}

void zorynth::ColliderComponent::SetGenerateOverlapEvents(bool generate) {
  m_generateOverlapEvents = generate;
  if (IsRegistered()) {
    GetScene().SetGenerateOverlapEvents(m_body, generate);
  }
}

void zorynth::ColliderComponent::SetGenerateStayEvents(bool generate) {
  m_generateStayEvents = generate;
  if (IsRegistered()) {
    GetScene().SetGenerateStayEvents(m_body, generate);
  }
}

void zorynth::ColliderComponent::SetEnabled(bool isEnabled) {
  m_isEnabled = isEnabled;
  if (IsRegistered()) {
    GetScene().SetEnabled(m_body, isEnabled);
  }
}

void zorynth::ColliderComponent::SetBullet(bool isBullet) {
  m_isBullet = isBullet;
  if (IsRegistered()) {
    GetScene().SetBullet(m_body, isBullet);
  }
}

sf::Vector2f zorynth::ColliderComponent::GetVelocity() const {
  return IsRegistered() ? GetScene().GetEffectiveVelocity(m_body)
                        : m_desiredVelocity;
}

bool zorynth::ColliderComponent::IsSleeping() const {
  return IsRegistered() && GetScene().IsSleeping(m_body);
}

bool zorynth::ColliderComponent::IsRegistered() const {
  return m_physics != nullptr && m_physics->GetScene().IsValid(m_body);
}

bool zorynth::ColliderComponent::IsSimulated() const {
  return m_mobility == physics::Mobility::Movable && m_isEnabled &&
         IsRegistered() && !GetScene().IsSleeping(m_body);
}

bool zorynth::ColliderComponent::ConsumeVelocityFeedback(
    sf::Vector2f &velocity) {
  if (!m_hasVelocityFeedback) {
    return false;
  }
  m_hasVelocityFeedback = false;
  velocity = m_velocityFeedback;
  return true;
}

void zorynth::ColliderComponent::RefreshShape() {
  if (IsRegistered()) {
    GetScene().SetShape(m_body, BuildLocalShape());
  }
}

bool zorynth::ColliderComponent::ComputeBodyPose(sf::Vector2f &position,
                                                 sf::Angle &rotation) const {
  if (!m_transform.IsValid()) {
    return false;
  }
  const Transform &transform = m_transform.Get();
  rotation = transform.GetRotation();
  position = transform.GetPosition() + m_offset.rotatedBy(rotation);
  return true;
}

void zorynth::ColliderComponent::PushPoseToBody() {
  sf::Vector2f position{};
  sf::Angle rotation = sf::Angle::Zero;
  if (ComputeBodyPose(position, rotation)) {
    GetScene().SetTransform(m_body, position, rotation);
  }
}

void zorynth::ColliderComponent::PullPositionFromBody() {
  if (!m_transform.IsValid()) {
    return;
  }
  Transform &transform = m_transform.Get();
  const sf::Vector2f bodyPosition = GetScene().GetPosition(m_body);
  transform.SetPosition(bodyPosition -
                        m_offset.rotatedBy(transform.GetRotation()));
  m_velocityFeedback = GetScene().GetEffectiveVelocity(m_body);
  m_hasVelocityFeedback = true;
}

zorynth::physics::PhysicsScene &zorynth::ColliderComponent::GetScene() const {
  return m_physics->GetScene();
}
