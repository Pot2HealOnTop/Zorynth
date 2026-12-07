#ifndef __UI_WORLD_VIEW
#define __UI_WORLD_VIEW

#include "assets/AssetHandle.h"
#include "core/Camera.h"
#include "core/EntityDirectory.h"
#include "ui/UIElement.h"
#include <SFML/Graphics/RenderTexture.hpp>
#include <memory>
#include <string>

namespace zorynth {
class EntityAsset;
class SceneAsset;
class World;

class UIWorldView : public UIElement {
public:
  static constexpr float ZoomStep = 1.1f;
  static constexpr float MinZoom = 0.25f;
  static constexpr float MaxZoom = 8.f;
  static constexpr float PickRadius = 16.f;
  static constexpr float ClickTolerance = 4.f;

  UIWorldView();
  ~UIWorldView() override;

  World &GetWorld();
  void ShowEntity(const AssetHandle<EntityAsset> &asset);
  void ShowScene(const AssetHandle<SceneAsset> &asset);
  bool ConsumePickedEntity(std::string &id);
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

  std::unique_ptr<World> m_world;
  sf::RenderTexture m_texture;
  bool m_hasRendered = false;
  AssetHandle<EntityAsset> m_shownEntity;
  AssetHandle<SceneAsset> m_shownScene;
  EntityDirectory m_sceneDirectory;
  std::string m_pickedEntityId;
  bool m_hasPickedEntity = false;
  bool m_isDragging = false;
  bool m_hasShownContentChanged = false;
  bool m_isShowingDebug = false;
  Camera m_camera;
  sf::Vector2f m_pressPoint;
  sf::Vector2f m_pressCameraPosition;
};
} // namespace zorynth

#endif // __UI_WORLD_VIEW
