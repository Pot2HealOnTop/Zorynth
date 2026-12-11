#ifndef __TARGET_ASSIGNMENT
#define __TARGET_ASSIGNMENT

#include "core/Handle.h"

namespace zorynth {
class Entity;
class Transform;

void AssignTarget(Entity &entity, Handle<const Transform> target);
} // namespace zorynth

#endif // __TARGET_ASSIGNMENT
