#include "core/Object.h"
#include "core/ObjectRegistry.h"

zorynth::Object::Object() { ObjectRegistry::AdoptPending(*this); }
