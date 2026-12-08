#ifndef __CAMERA_SHAKE_ON_SLASH_COMPONENT
#define __CAMERA_SHAKE_ON_SLASH_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/CameraShake.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <utility>

namespace zorynth {
class CameraManager;
class SlashComponent;

class CameraShakeOnSlashComponent : public Component {
public:
  explicit CameraShakeOnSlashComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSlash(Handle<SlashComponent> slash);
  Handle<SlashComponent> GetSlash() { return m_slash; }
  Handle<const SlashComponent> GetSlash() const { return m_slash; }

  void SetShake(AssetHandle<CameraShakeAsset> shake) {
    m_shake = std::move(shake);
  }
  const AssetHandle<CameraShakeAsset> &GetShake() const { return m_shake; }

private:
  Handle<SlashComponent> m_slash;
  AssetHandle<CameraShakeAsset> m_shake;
  bool m_wasSlashing = false;
  CameraManager *m_cameras = nullptr;
};
} // namespace zorynth

#endif // __CAMERA_SHAKE_ON_SLASH_COMPONENT
