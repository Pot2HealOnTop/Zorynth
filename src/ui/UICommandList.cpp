#include "ui/UICommandList.h"
#include "core/Fatal.h"
#include "data/BindableValue.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElement.h"
#include "ui/UIScreen.h"
#include <utility>

void zorynth::UICommandList::Clear() {
  Unbind();
  for (int index = 0; index < m_callCount; index++) {
    m_calls[index] = Call{};
  }
  m_callCount = 0;
}

void zorynth::UICommandList::AddCall(const UICommand &command) {
  if (m_callCount >= MaxCalls) {
    Fatal("UICommandList::AddCall: too many calls, cannot add '" +
          std::string(command.GetName()) + "'");
  }
  m_calls[m_callCount].Command = &command;
  m_callCount++;
}

void zorynth::UICommandList::AddValueParam(
    std::unique_ptr<DataSourceBase> value) {
  if (value == nullptr) {
    Fatal("UICommandList::AddValueParam: value is null");
  }
  AddParam().Value = std::move(value);
}

void zorynth::UICommandList::AddSourceParam(std::string_view sourceName) {
  AddParam().SourceName = sourceName;
}

void zorynth::UICommandList::AddElementParam(std::string_view elementName) {
  AddParam().ElementName = elementName;
}

void zorynth::UICommandList::Bind(DataSourceRegistry &registry,
                                  UIElement &self) {
  Unbind();
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    Call &call = m_calls[callIndex];
    if (call.ParamCount != call.Command->GetParamCount()) {
      Fatal("UICommandList::Bind: command '" +
            std::string(call.Command->GetName()) + "' expects " +
            std::to_string(call.Command->GetParamCount()) + " params, got " +
            std::to_string(call.ParamCount));
    }
    for (int index = 0; index < call.ParamCount; index++) {
      BindParam(call.Params[index], registry, self);
    }
  }
  m_isBound = true;
}

void zorynth::UICommandList::Unbind() {
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    Call &call = m_calls[callIndex];
    for (int index = 0; index < call.ParamCount; index++) {
      Param &param = call.Params[index];
      param.Argument = {};
      param.Element = {};
      param.SourceAccess.Reset();
    }
  }
  m_isBound = false;
}

void zorynth::UICommandList::Execute() const {
  if (!m_isBound) {
    Fatal("UICommandList::Execute: the command list is not bound");
  }
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    const Call &call = m_calls[callIndex];
    UICommandArgument arguments[UICommand::MaxParams];
    for (int index = 0; index < call.ParamCount; index++) {
      const Param &param = call.Params[index];
      arguments[index] = param.Argument;
      if (!param.ElementName.empty()) {
        arguments[index].Element = &param.Element.Get();
      }
    }
    call.Command->Execute(arguments, call.ParamCount);
  }
}

zorynth::UICommandList::Param &zorynth::UICommandList::AddParam() {
  if (m_callCount == 0) {
    Fatal("UICommandList: a param needs a call first");
  }
  Call &call = m_calls[m_callCount - 1];
  if (call.ParamCount >= UICommand::MaxParams) {
    Fatal("UICommandList: too many params for command '" +
          std::string(call.Command->GetName()) + "'");
  }
  Param &param = call.Params[call.ParamCount];
  call.ParamCount++;
  return param;
}

void zorynth::UICommandList::BindParam(Param &param,
                                       DataSourceRegistry &registry,
                                       UIElement &self) {
  if (param.Value != nullptr) {
    param.Argument.Source = param.Value.get();
    return;
  }
  if (!param.ElementName.empty()) {
    param.Element = FindElement(self, param.ElementName);
    return;
  }
  DataSourceBase *source = FindScopedSource(&self, param.SourceName);
  if (source == nullptr) {
    param.SourceAccess = registry.AcquireDeclared(param.SourceName);
    source = &param.SourceAccess.GetSource();
  }
  param.Argument.Source = source;
}

zorynth::Handle<zorynth::UIElement>
zorynth::UICommandList::FindElement(UIElement &self,
                                    std::string_view elementName) {
  if (elementName == SelfReference) {
    return HandleOf<UIElement>(self);
  }
  UIElement *top = &self;
  while (dynamic_cast<UIScreen *>(top) == nullptr &&
         top->GetParent().IsValid()) {
    top = &top->GetParent().Get();
  }
  const Handle<UIElement> found = top->FindChild<UIElement>(elementName);
  if (!found.IsValid()) {
    Fatal("UICommandList::Bind: no element '" + std::string(elementName) +
          "' in the screen");
  }
  return found;
}
