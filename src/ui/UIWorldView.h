#ifndef __UI_WORLD_VIEW
#define __UI_WORLD_VIEW

#include "assets/AssetHandle.h"
#include "core/Camera.h"
#include "core/EntityDirectory.h"
#include "ui/UIElement.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class EntityAsset;
class SceneAsset;
class Transform;
class World;

class UIWorldView : public UIElement {
public:
  static constexpr float ZoomStep = 1.1f;
  static constexpr float MinZoom = 0.25f;
  static constexpr float MaxZoom = 8.f;
  static constexpr float PickRadius = 16.f;
  static constexpr float ClickTolerance = 4.f;
  static constexpr float GizmoSize = 12.f;
  static constexpr sf::Color GizmoFillColor{255, 200, 40, 120};
  static constexpr sf::Color GizmoOutlineColor{255, 200, 40};
  static constexpr float RotationHandleDistance = 32.f;
  static constexpr float RotationHandleRadius = 6.f;
  static constexpr float ScaleHandleDistance = 32.f;
  static constexpr float ScaleHandleSize = 10.f;
  static constexpr float ScaleStep = 0.1f;
  static constexpr sf::Color SelectionOutlineColor{255, 200, 40, 200};
  static constexpr float SelectionOutlineThickness = 2.f;

  UIWorldView();
  ~UIWorldView() override;

  World &GetWorld();
  void ShowEntity(const AssetHandle<EntityAsset> &asset);
  void ShowScene(const AssetHandle<SceneAsset> &asset);
  bool ConsumePickedEntity(std::string &id);
  std::string FindEntityIdAt(sf::Vector2f point) const;
  void SetSelectedEntity(std::string_view id);
  bool ConsumeMovedEntity(std::string &id, sf::Vector2f &localPosition);
  bool ConsumeRotatedEntity(std::string &id, sf::Angle &localRotation);
  bool ConsumeScaledEntity(std::string &id, sf::Vector2f &localScale);
  void SetSimulating(bool isSimulating) { m_isSimulating = isSimulating; }
  bool IsSimulating() const { return m_isSimulating; }
  void Describe(FieldVisitor &visitor) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void OnRenderOffscreen() override;
  bool OnPointerPressed(sf::Vector2f point) override;
  void OnPointerDragged(sf::Vector2f point) override;
  void OnPointerReleased() override;
  bool OnScroll(float delta) override;
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  sf::Vector2f ToWorldPoint(sf::Vector2f point) const;
  void PickEntity(sf::Vector2f point);
  int FindEntityByOrigin(sf::Vector2f worldPoint) const;
  int FindEntityByVisual(sf::Vector2f worldPoint) const;
  Handle<Transform> FindSelectedTransform() const;
  void DrawGizmo();
  void DrawSelectionBounds();
  bool IsOnGizmo(sf::Vector2f point) const;
  void MoveSelectedEntity(sf::Vector2f point);
  sf::Vector2f GetRotationHandlePosition(const Transform &transform) const;
  void DrawRotationHandle(const Transform &transform);
  bool IsOnRotationHandle(sf::Vector2f point) const;
  sf::Angle ComputePointerAngle(sf::Vector2f point) const;
  void RotateSelectedEntity(sf::Vector2f point);
  sf::Vector2f GetScaleHandlePosition(const Transform &transform) const;
  void DrawScaleHandle(const Transform &transform);
  bool IsOnScaleHandle(sf::Vector2f point) const;
  float ComputePointerDistance(sf::Vector2f point) const;
  void ScaleSelectedEntity(sf::Vector2f point);

  std::unique_ptr<World> m_world;
  sf::RenderTexture m_texture;
  bool m_hasRendered = false;
  AssetHandle<EntityAsset> m_shownEntity;
  AssetHandle<SceneAsset> m_shownScene;
  EntityDirectory m_sceneDirectory;
  std::string m_pickedEntityId;
  bool m_hasPickedEntity = false;
  std::string m_selectedEntityId;
  bool m_isMovingEntity = false;
  sf::Vector2f m_moveOffset;
  bool m_hasMovedEntity = false;
  std::string m_movedEntityId;
  sf::Vector2f m_movedEntityPosition;
  bool m_isRotatingEntity = false;
  sf::Angle m_rotateOffset;
  bool m_hasRotatedEntity = false;
  std::string m_rotatedEntityId;
  sf::Angle m_rotatedEntityRotation;
  bool m_isScalingEntity = false;
  float m_scaleStartDistance = 0.f;
  sf::Vector2f m_scaleStartLocal;
  bool m_hasScaledEntity = false;
  std::string m_scaledEntityId;
  sf::Vector2f m_scaledEntityScale;
  bool m_isDragging = false;
  bool m_hasShownContentChanged = false;
  bool m_isShowingDebug = false;
  bool m_isSimulating = false;
  Camera m_camera;
  sf::Vector2f m_pressPoint;
  sf::Vector2f m_pressCameraPosition;
};
} // namespace zorynth

#endif // __UI_WORLD_VIEW
