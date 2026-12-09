#ifndef __COMMAND_QUEUE
#define __COMMAND_QUEUE

#include "core/GlobalCommand.h"
#include "core/Handle.h"

namespace zorynth {
class ZObject;

class CommandQueue {
public:
  static constexpr int MaxCalls = 32;

  void Enqueue(Handle<ZObject> owner, const GlobalCommand &command,
               const GlobalCommandArgument *arguments, int argumentCount);
  void Execute(const CommandContext &context);
  void Clear();

  int GetCount() const { return m_count; }

private:
  struct Call {
    Handle<ZObject> Owner;
    const GlobalCommand *Command = nullptr;
    GlobalCommandArgument Arguments[GlobalCommand::MaxParams]{};
    int ArgumentCount = 0;
  };

  Call m_calls[MaxCalls]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __COMMAND_QUEUE
