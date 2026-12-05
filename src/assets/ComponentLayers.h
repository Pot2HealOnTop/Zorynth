#ifndef __COMPONENT_LAYERS
#define __COMPONENT_LAYERS

#include "core/Handle.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"

namespace zorynth {
class AssetManager;
class Entity;
class World;

class ComponentLayers {
public:
  static constexpr int MaxLayers = YamlHierarchy::MaxDepth + 1;

  static void Check(YamlNode components);

  void Add(YamlNode components);
  Handle<Entity> Spawn(World &world, AssetManager &assets) const;

private:
  static void AddComponents(Entity &entity, YamlNode components);
  static void ApplyComponents(Handle<Entity> entity, YamlNode components,
                              AssetManager &assets);

  YamlNode m_layers[MaxLayers]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __COMPONENT_LAYERS
