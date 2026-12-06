#ifndef __COMPONENT_LAYERS
#define __COMPONENT_LAYERS

#include "core/Handle.h"
#include "yaml/YamlHierarchy.h"
#include "yaml/YamlNode.h"
#include <string_view>

namespace zorynth {
class AssetManager;
class Entity;
class EntityDirectory;
class World;

class ComponentLayers {
public:
  static constexpr std::string_view DebugComponentsKey = "debug_components";
  static constexpr int LayersPerLevel = 2;
  static constexpr int MaxLayers =
      LayersPerLevel * (YamlHierarchy::MaxDepth + 1);

  static void Check(YamlNode components);
  static void CheckDebug(YamlNode debugComponents);

  void Add(YamlNode components);
  void AddDebug(YamlNode debugComponents);
  Handle<Entity> Spawn(World &world, AssetManager &assets) const;
  Handle<Entity> Create(World &world) const;
  void Apply(Handle<Entity> entity, AssetManager &assets,
             const EntityDirectory *directory) const;

private:
  static void AddComponents(Entity &entity, YamlNode components);
  static void ApplyComponents(Handle<Entity> entity, YamlNode components,
                              AssetManager &assets,
                              const EntityDirectory *directory);

  YamlNode m_layers[MaxLayers]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __COMPONENT_LAYERS
