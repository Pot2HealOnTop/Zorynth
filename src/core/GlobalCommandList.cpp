#include "core/GlobalCommandList.h"
#include "core/CommandQueue.h"
#include "core/Fatal.h"
#include "data/DataSourceRegistry.h"
#include <utility>

void zorynth::GlobalCommandList::Clear() {
  Unbind();
  for (int index = 0; index < m_callCount; index++) {
    m_calls[index] = Call{};
  }
  m_callCount = 0;
}

void zorynth::GlobalCommandList::AddCall(const GlobalCommand &command) {
  if (m_callCount >= MaxCalls) {
    Fatal("GlobalCommandList::AddCall: too many calls, cannot add '" +
          std::string(command.GetName()) + "'");
  }
  m_calls[m_callCount].Command = &command;
  m_callCount++;
}

void zorynth::GlobalCommandList::AddValueParam(
    std::unique_ptr<DataSourceBase> value) {
  if (value == nullptr) {
    Fatal("GlobalCommandList::AddValueParam: value is null");
  }
  AddParam().Value = std::move(value);
}

void zorynth::GlobalCommandList::AddSourceParam(std::string_view sourceName) {
  AddParam().SourceName = sourceName;
}

void zorynth::GlobalCommandList::AddContextParam() {
  AddParam().IsContext = true;
}

void zorynth::GlobalCommandList::Bind(DataSourceRegistry &registry) {
  Unbind();
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    Call &call = m_calls[callIndex];
    if (call.ParamCount != call.Command->GetParamCount()) {
      Fatal("GlobalCommandList::Bind: command '" +
            std::string(call.Command->GetName()) + "' expects " +
            std::to_string(call.Command->GetParamCount()) + " params, got " +
            std::to_string(call.ParamCount));
    }
    for (int index = 0; index < call.ParamCount; index++) {
      Param &param = call.Params[index];
      if (!param.SourceName.empty()) {
        param.SourceAccess = registry.AcquireDeclared(param.SourceName);
      }
    }
  }
  m_isBound = true;
}

void zorynth::GlobalCommandList::Unbind() {
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    Call &call = m_calls[callIndex];
    for (int index = 0; index < call.ParamCount; index++) {
      call.Params[index].SourceAccess.Reset();
    }
  }
  m_isBound = false;
}

void zorynth::GlobalCommandList::Enqueue(CommandQueue &queue,
                                         Handle<ZObject> owner) const {
  if (!m_isBound) {
    Fatal("GlobalCommandList::Enqueue: the command list is not bound");
  }
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    const Call &call = m_calls[callIndex];
    GlobalCommandArgument arguments[GlobalCommand::MaxParams];
    for (int index = 0; index < call.ParamCount; index++) {
      arguments[index] = CreateArgument(call.Params[index]);
    }
    queue.Enqueue(owner, *call.Command, arguments, call.ParamCount);
  }
}

zorynth::GlobalCommandList::Param &zorynth::GlobalCommandList::AddParam() {
  if (m_callCount == 0) {
    Fatal("GlobalCommandList: a param needs a call first");
  }
  Call &call = m_calls[m_callCount - 1];
  if (call.ParamCount >= GlobalCommand::MaxParams) {
    Fatal("GlobalCommandList: too many params for command '" +
          std::string(call.Command->GetName()) + "'");
  }
  Param &param = call.Params[call.ParamCount];
  call.ParamCount++;
  return param;
}

zorynth::GlobalCommandArgument
zorynth::GlobalCommandList::CreateArgument(const Param &param) {
  GlobalCommandArgument argument;
  if (param.Value != nullptr) {
    argument.Source = param.Value.get();
  } else if (param.SourceAccess.IsValid()) {
    argument.Source = &param.SourceAccess.GetSource();
  }
  return argument;
}
