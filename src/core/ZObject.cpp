#include "core/ZObject.h"
#include "core/ZObjectRegistry.h"

zorynth::ZObject::ZObject() { ZObjectRegistry::AdoptPending(*this); }
