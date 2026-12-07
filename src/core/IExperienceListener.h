#ifndef __IEXPERIENCE_LISTENER
#define __IEXPERIENCE_LISTENER

#include "core/Handle.h"

namespace zorynth {
class ExperienceComponent;

class IExperienceListener {
public:
  virtual ~IExperienceListener() = default;

  virtual void OnLevelUp(Handle<ExperienceComponent>, int) {}
};
} // namespace zorynth

#endif // __IEXPERIENCE_LISTENER
