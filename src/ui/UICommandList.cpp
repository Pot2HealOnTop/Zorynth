#include "ui/UICommandList.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "data/BindableValue.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElement.h"
#include <utility>

void zorynth::UICommandList::Clear() {
  Unbind();
  for (int index = 0; index < m_callCount; index++) {
    m_calls[index] = Call{};
  }
  m_callCount = 0;
  for (int index = 0; index < m_passedCount; index++) {
    m_passed[index] = PassedSource{};
  }
  m_passedCount = 0;
  m_globalCalls.Clear();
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

void zorynth::UICommandList::AddSourcesParam() {
  Param &param = AddParam();
  param.IsPassedSources = true;
  param.FirstPassed = m_passedCount;
}

void zorynth::UICommandList::AddPassedSource(std::string_view name,
                                             std::string_view sourceName) {
  if (m_callCount == 0) {
    Fatal("UICommandList::AddPassedSource: a passed source needs a call");
  }
  Call &call = m_calls[m_callCount - 1];
  if (call.ParamCount == 0 ||
      !call.Params[call.ParamCount - 1].IsPassedSources) {
    Fatal("UICommandList::AddPassedSource: the last param does not pass "
          "sources");
  }
  if (m_passedCount >= UIPassedSources::MaxSources) {
    Fatal("UICommandList::AddPassedSource: too many passed sources, cannot "
          "add '" +
          std::string(name) + "'");
  }
  m_passed[m_passedCount].Name = name;
  m_passed[m_passedCount].SourceName = sourceName;
  m_passedCount++;
  call.Params[call.ParamCount - 1].PassedCount++;
}

void zorynth::UICommandList::Bind(const GameContext &context, UIElement &self) {
  Unbind();
  DataSourceRegistry &registry = context.DataSources;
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
  m_globalCalls.Bind(registry);
  m_commands = &context.Commands;
  m_globalCallOwner = FindGlobalCallOwner(self);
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
  for (int index = 0; index < m_passedCount; index++) {
    m_passed[index].Source = nullptr;
    m_passed[index].Access.Reset();
  }
  m_globalCalls.Unbind();
  m_commands = nullptr;
  m_globalCallOwner.Reset();
  m_isBound = false;
}

void zorynth::UICommandList::Execute() const {
  if (!m_isBound) {
    Fatal("UICommandList::Execute: the command list is not bound");
  }
  for (int callIndex = 0; callIndex < m_callCount; callIndex++) {
    const Call &call = m_calls[callIndex];
    UICommandArgument arguments[UICommand::MaxParams];
    UIPassedSources passedSources[UICommand::MaxParams];
    for (int index = 0; index < call.ParamCount; index++) {
      const Param &param = call.Params[index];
      arguments[index] = param.Argument;
      if (param.IsPassedSources) {
        FillPassedSources(param, passedSources[index]);
        arguments[index].PassedSources = &passedSources[index];
      }
      if (!param.ElementName.empty()) {
        arguments[index].Element = &param.Element.Get();
      }
    }
    call.Command->Execute(arguments, call.ParamCount);
  }
  if (!m_globalCalls.IsEmpty()) {
    m_globalCalls.Enqueue(*m_commands, m_globalCallOwner);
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
  if (param.IsPassedSources) {
    for (int index = 0; index < param.PassedCount; index++) {
      PassedSource &passed = m_passed[param.FirstPassed + index];
      passed.Source = FindScopedSource(&self, passed.SourceName);
      if (passed.Source == nullptr) {
        passed.Access = registry.AcquireDeclared(passed.SourceName);
        passed.Source = &passed.Access.GetSource();
      }
    }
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

zorynth::Handle<zorynth::ZObject>
zorynth::UICommandList::FindGlobalCallOwner(UIElement &self) {
  UIElement *root = &self;
  while (root->GetParent().IsValid()) {
    root = &root->GetParent().Get();
  }
  return HandleOf<ZObject>(*root);
}

zorynth::Handle<zorynth::UIElement>
zorynth::UICommandList::FindElement(UIElement &self,
                                    std::string_view elementName) {
  if (elementName == SelfReference) {
    return HandleOf<UIElement>(self);
  }
  const Handle<UIElement> found =
      self.FindAssetRoot().FindChild<UIElement>(elementName);
  if (!found.IsValid()) {
    Fatal("UICommandList::Bind: no element '" + std::string(elementName) +
          "' in the ui asset of the element");
  }
  return found;
}

void zorynth::UICommandList::FillPassedSources(const Param &param,
                                               UIPassedSources &sources) const {
  sources.Count = param.PassedCount;
  for (int index = 0; index < param.PassedCount; index++) {
    const PassedSource &passed = m_passed[param.FirstPassed + index];
    sources.Names[index] = passed.Name;
    sources.Sources[index] = passed.Source;
    sources.Accesses[index] =
        passed.Access.IsValid() ? &passed.Access : nullptr;
  }
}
