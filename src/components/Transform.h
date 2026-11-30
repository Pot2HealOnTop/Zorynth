#ifndef __TRANSFORM
#define __TRANSFORM

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/Graphics/Transform.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>

// TODO: implementer l' interface sf::Transformable
namespace zorynth {
class Transform : public Component {
public:
  static constexpr std::size_t MaxChildren = 32;

  explicit Transform(Handle<Entity> owner) : Component(owner) {}
  ~Transform() override;

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  sf::Vector2f GetLocalPosition() const;
  sf::Angle GetLocalRotation() const;
  void SetLocalPosition(sf::Vector2f position);
  void SetLocalRotation(sf::Angle rotation);
  void SetLocal(sf::Vector2f position, sf::Angle rotation);

  sf::Vector2f GetPosition() const;
  sf::Angle GetRotation() const;
  void SetPosition(sf::Vector2f position);
  void SetRotation(sf::Angle rotation);

  void Translate(sf::Vector2f worldDelta);
  void TranslateLocal(sf::Vector2f localDelta);
  void Rotate(sf::Angle delta);

  sf::Vector2f TransformPoint(sf::Vector2f localPoint) const;
  sf::Vector2f InverseTransformPoint(sf::Vector2f worldPoint) const;
  sf::Vector2f TransformDirection(sf::Vector2f localDirection) const;
  sf::Vector2f InverseTransformDirection(sf::Vector2f worldDirection) const;

  const sf::Transform &GetLocalMatrix() const { return m_local; }
  const sf::Transform &GetWorldMatrix() const;

  void SetParent(Handle<Transform> parent, bool keepWorldTransform = true);
  Handle<Transform> GetParent() { return m_parent; }
  Handle<const Transform> GetParent() const { return m_parent; }
  std::size_t GetChildCount() const { return m_childCount; }
  Handle<Transform> GetChild(std::size_t index);
  Handle<const Transform> GetChild(std::size_t index) const;
  bool IsDescendantOf(Handle<const Transform> other) const;
  void DetachChildren(bool keepWorldTransform = true);

private:
  static sf::Transform Compose(sf::Vector2f position, sf::Angle rotation);
  static sf::Vector2f ExtractPosition(const sf::Transform &matrix);
  static sf::Angle ExtractRotation(const sf::Transform &matrix);

  void MarkWorldDirty();
  void AddChild(Transform &child);
  void RemoveChild(const Transform &child);
  const Handle<Transform> &ChildAt(std::size_t index) const;

  sf::Transform m_local;
  // Cache de la matrice monde, recalculé à la demande par GetWorldMatrix()
  // (const) quand un parent ou le local a changé : d'où mutable.
  mutable sf::Transform m_world;
  mutable bool m_worldDirty = true;

  Handle<Transform> m_parent;
  Handle<Transform> m_children[MaxChildren]{};
  std::size_t m_childCount = 0;
};
} // namespace zorynth

#endif // __TRANSFORM
