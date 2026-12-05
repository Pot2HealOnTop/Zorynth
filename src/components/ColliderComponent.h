#ifndef __COLLIDER_COMPONENT
#define __COLLIDER_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "physics/CollisionChannel.h"
#include "physics/Geometry.h"
#include "physics/PhysicsTypes.h"
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstdint>

namespace zorynth {
namespace physics {
class PhysicsScene;
}
class Transform;
class PhysicsManager;

class ColliderComponent : public Component {
public:
  static constexpr float DefaultWeight = 1.f;
  static constexpr int MaxListeners = 4;

  explicit ColliderComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) final;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) final;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetOffset(sf::Vector2f offset);
  sf::Vector2f GetOffset() const { return m_offset; }

  // La mobilité ne peut plus changer une fois le body créé.
  void SetMobility(physics::Mobility mobility);
  physics::Mobility GetMobility() const { return m_mobility; }

  void SetTrigger(bool isTrigger);
  bool IsTrigger() const { return m_isTrigger; }

  void SetProfile(const physics::CollisionProfile &profile);
  void SetChannel(physics::CollisionChannel channel);
  void SetResponse(physics::CollisionChannel channel,
                   physics::CollisionResponse response);
  const physics::CollisionProfile &GetProfile() const { return m_profile; }

  void SetWeight(float weight);
  float GetWeight() const { return m_weight; }

  void SetGenerateOverlapEvents(bool generate);
  bool GetGenerateOverlapEvents() const { return m_generateOverlapEvents; }

  void SetGenerateStayEvents(bool generate);
  bool GetGenerateStayEvents() const { return m_generateStayEvents; }

  void SetEnabled(bool isEnabled);
  bool IsEnabled() const { return m_isEnabled; }

  void SetBullet(bool isBullet);
  bool IsBullet() const { return m_isBullet; }

  void SetDesiredVelocity(sf::Vector2f velocity) { m_desiredVelocity = velocity; }
  sf::Vector2f GetDesiredVelocity() const { return m_desiredVelocity; }

  sf::Vector2f GetVelocity() const;
  bool IsSleeping() const;
  bool IsRegistered() const;
  // Vrai si le body est simulé par la physique : enregistré, mobile, activé et
  // éveillé.
  bool IsSimulated() const;

  // Renvoie une seule fois la vitesse effective produite par chaque pas
  // physique (après collisions) : entre deux pas, rien n'est renvoyé.
  bool ConsumeVelocityFeedback(sf::Vector2f &velocity);
  physics::BodyId GetBodyId() const { return m_body; }

  virtual physics::Shape BuildLocalShape() const = 0;

protected:
  virtual void Initialize_impl(const GameContext &context) = 0;
  virtual void CleanUp_impl(const GameContext &context) = 0;

  void RefreshShape();

private:
  friend class PhysicsManager;

  void DescribeProfile(FieldVisitor &visitor);
  bool ComputeBodyPose(sf::Vector2f &position, sf::Angle &rotation) const;
  void PushPoseToBody();
  void PullPositionFromBody();
  physics::PhysicsScene &GetScene() const;

  Handle<Transform> m_transform;
  sf::Vector2f m_offset{};
  physics::Mobility m_mobility = physics::Mobility::Movable;
  physics::CollisionProfile m_profile = physics::profile::StaticWorld();
  float m_weight = DefaultWeight;
  bool m_isTrigger = false;
  bool m_generateOverlapEvents = false;
  bool m_generateStayEvents = false;
  bool m_isEnabled = true;
  bool m_isBullet = false;
  sf::Vector2f m_desiredVelocity{};
  sf::Vector2f m_velocityFeedback{};
  bool m_hasVelocityFeedback = false;

  Handle<ZObject> m_listeners[MaxListeners]{};
  int m_listenerCount = 0;

  PhysicsManager *m_physics = nullptr;
  physics::BodyId m_body{};
  std::uint32_t m_registrationIndex = 0;
};
} // namespace zorynth

#endif // __COLLIDER_COMPONENT
