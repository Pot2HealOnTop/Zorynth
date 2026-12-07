#ifndef __EDITOR_COMPONENT_DESCRIBER
#define __EDITOR_COMPONENT_DESCRIBER

#include "core/Handle.h"
#include <memory>

namespace zorynth {
class AssetManager;
class Entity;
class FieldVisitor;
class World;
struct ComponentType;

class EditorComponentDescriber {
public:
  explicit EditorComponentDescriber(AssetManager &assets);
  ~EditorComponentDescriber();

  void Describe(const ComponentType &type, FieldVisitor &visitor);

private:
  std::unique_ptr<World> m_world;
  Handle<Entity> m_entity;
};
} // namespace zorynth

#endif // __EDITOR_COMPONENT_DESCRIBER
