#ifndef __TRANSFORM
#define __TRANSFORM

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/Graphics/Transform.hpp>
#include <SFML/Graphics/Transformable.hpp>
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
  void Describe(FieldVisitor &visitor) override;
#ifdef ZORYNTH_DEBUG
  void DrawDebug(sf::RenderTarget &target) const override;
#endif

  sf::Vector2f GetLocalPosition() const { return m_local.getPosition(); }
  sf::Angle GetLocalRotation() const { return m_local.getRotation(); }
  sf::Vector2f GetLocalScale() const { return m_local.getScale(); }
  void SetLocalPosition(sf::Vector2f position);
  void SetLocalRotation(sf::Angle rotation);
  void SetLocalScale(sf::Vector2f scale);
  void SetLocal(sf::Vector2f position, sf::Angle rotation);
  void SetLocal(sf::Vector2f position, sf::Angle rotation, sf::Vector2f scale);

  sf::Vector2f GetPosition() const;
  sf::Angle GetRotation() const;
  sf::Vector2f GetLossyScale() const;
  void SetPosition(sf::Vector2f position);
  void SetRotation(sf::Angle rotation);

  void Translate(sf::Vector2f worldDelta);
  void TranslateLocal(sf::Vector2f localDelta);
  void Rotate(sf::Angle delta);
  void Scale(sf::Vector2f factor);

  sf::Vector2f TransformPoint(sf::Vector2f localPoint) const;
  sf::Vector2f InverseTransformPoint(sf::Vector2f worldPoint) const;
  sf::Vector2f TransformDirection(sf::Vector2f localDirection) const;
  sf::Vector2f InverseTransformDirection(sf::Vector2f worldDirection) const;

  const sf::Transform &GetLocalMatrix() const { return m_local.getTransform(); }
  const sf::Transform &GetWorldMatrix() const;
  const sf::Transform &GetInverseWorldMatrix() const;

  void SetParent(Handle<Transform> parent, bool keepWorldTransform = true);
  Handle<Transform> GetParent() { return m_parent; }
  Handle<const Transform> GetParent() const { return m_parent; }
  std::size_t GetChildCount() const { return m_childCount; }
  Handle<Transform> GetChild(std::size_t index);
  Handle<const Transform> GetChild(std::size_t index) const;
  bool IsDescendantOf(Handle<const Transform> other) const;
  void DetachChildren(bool keepWorldTransform = true);

private:
  static sf::Vector2f ExtractPosition(const sf::Transform &matrix);
  static sf::Angle ExtractRotation(const sf::Transform &matrix);
  static sf::Vector2f ExtractLossyScale(const sf::Transform &matrix);

  void SetLocalMatrix(const sf::Transform &matrix);
  void MarkWorldDirty();
  void AddChild(Transform &child);
  void RemoveChild(const Transform &child);
  const Handle<Transform> &ChildAt(std::size_t index) const;

  sf::Transformable m_local;
  // Cache de la matrice monde et de son inverse, recalculés à la demande par
  // les getters (const) quand un parent ou le local a changé : d'où mutable.
  mutable sf::Transform m_world;
  mutable sf::Transform m_inverseWorld;
  mutable bool m_worldDirty = true;
  mutable bool m_inverseWorldDirty = true;

  Handle<Transform> m_parent;
  Handle<Transform> m_children[MaxChildren]{};
  std::size_t m_childCount = 0;
};
} // namespace zorynth

#endif // __TRANSFORM
