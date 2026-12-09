#include "core/CommandQueue.h"
#include "core/Fatal.h"
#include "core/ZObject.h"

void zorynth::CommandQueue::Enqueue(Handle<ZObject> owner,
                                    const GlobalCommand &command,
                                    const GlobalCommandArgument *arguments,
                                    int argumentCount) {
  if (!owner.IsValid()) {
    Fatal("CommandQueue::Enqueue: invalid owner");
  }
  if (argumentCount < 0 || argumentCount > GlobalCommand::MaxParams) {
    Fatal("CommandQueue::Enqueue: invalid argument count");
  }
  if (m_count >= MaxCalls) {
    Fatal("CommandQueue::Enqueue: call capacity exceeded");
  }
  Call &call = m_calls[m_count];
  call.Owner = owner;
  call.Command = &command;
  for (int index = 0; index < argumentCount; index++) {
    call.Arguments[index] = arguments[index];
  }
  call.ArgumentCount = argumentCount;
  m_count++;
}

void zorynth::CommandQueue::Execute(const CommandContext &context) {
  for (int index = 0; index < m_count; index++) {
    const Call &call = m_calls[index];
    if (call.Owner.IsValid()) {
      call.Command->Execute(context, call.Arguments, call.ArgumentCount);
    }
  }
  Clear();
}

void zorynth::CommandQueue::Clear() {
  for (int index = 0; index < m_count; index++) {
    m_calls[index] = Call{};
  }
  m_count = 0;
}
