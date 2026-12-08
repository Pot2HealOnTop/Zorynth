#include "ui/UICommand.h"
#include "data/DataSourceValueType.h"
#include "ui/UIElement.h"

namespace {
std::string FormatParamPlaceholder(const zorynth::UICommandParam &param) {
  if (param.Kind == zorynth::UICommandParamKind::Element) {
    return "self";
  }
  if (param.Kind == zorynth::UICommandParamKind::Sources) {
    return "{}";
  }
  const zorynth::DataSourceValueType *type =
      zorynth::DataSourceValueType::FindByValueType(param.ValueType);
  const std::string placeholder =
      "<" +
      std::string(type == nullptr ? std::string_view("source")
                                  : type->GetName()) +
      ">";
  if (param.Kind == zorynth::UICommandParamKind::Write) {
    return "{source: " + placeholder + "}";
  }
  return placeholder;
}
constexpr int MaxCommands = 64;

struct CommandTable {
  const zorynth::UICommand *Commands[MaxCommands]{};
  int Count = 0;
};

CommandTable &GetTable() {
  static CommandTable table;
  return table;
}
} // namespace

zorynth::UICommand::UICommand(std::string_view name,
                              const UICommandParam *params, int paramCount)
    : m_name(name), m_paramCount(paramCount) {
  if (paramCount < 0 || paramCount > MaxParams) {
    Fatal("UICommand: command '" + std::string(name) +
          "' has an invalid param count");
  }
  for (int index = 0; index < paramCount; index++) {
    m_params[index] = params[index];
  }
  if (Find(name) != nullptr) {
    Fatal("UICommand: command '" + std::string(name) + "' is registered twice");
  }
  CommandTable &table = GetTable();
  if (table.Count >= MaxCommands) {
    Fatal("UICommand: too many commands, cannot add '" + std::string(name) +
          "'");
  }
  table.Commands[table.Count] = this;
  table.Count++;
}

std::string zorynth::UICommand::FormatTemplate() const {
  std::string text = "{command: " + std::string(m_name);
  if (m_paramCount > 0) {
    text += ", params: [";
    for (int index = 0; index < m_paramCount; index++) {
      if (index > 0) {
        text += ", ";
      }
      text += FormatParamTemplate(index);
    }
    text += "]";
  }
  return text + "}";
}

std::string zorynth::UICommand::FormatParamTemplate(int index) const {
  return FormatParamPlaceholder(GetParam(index));
}

const zorynth::UICommandParam &zorynth::UICommand::GetParam(int index) const {
  if (index < 0 || index >= m_paramCount) {
    Fatal("UICommand::GetParam: index out of range");
  }
  return m_params[index];
}

void zorynth::UICommand::Execute(const UICommandArgument *arguments,
                                 int argumentCount) const {
  CheckArguments(arguments, argumentCount);
  Run(arguments);
}

const zorynth::UICommand *zorynth::UICommand::Find(std::string_view name) {
  const CommandTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Commands[index]->GetName() == name) {
      return table.Commands[index];
    }
  }
  return nullptr;
}

int zorynth::UICommand::GetCount() { return GetTable().Count; }

void zorynth::UIPassedSources::PassTo(UIElement &element) const {
  for (int index = 0; index < Count; index++) {
    if (Accesses[index] != nullptr) {
      element.PassSource(Names[index], *Accesses[index]);
    } else {
      element.PassSource(Names[index], *Sources[index]);
    }
  }
}

const zorynth::UICommand &zorynth::UICommand::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("UICommand::Get: index out of range");
  }
  return *GetTable().Commands[index];
}

void zorynth::UICommand::CheckArguments(const UICommandArgument *arguments,
                                        int argumentCount) const {
  const std::string name(m_name);
  if (argumentCount != m_paramCount) {
    Fatal("UICommand::Execute: command '" + name + "' expects " +
          std::to_string(m_paramCount) + " params, got " +
          std::to_string(argumentCount));
  }
  for (int index = 0; index < argumentCount; index++) {
    const UICommandParam &param = m_params[index];
    const UICommandArgument &argument = arguments[index];
    if (param.Kind == UICommandParamKind::Sources) {
      if (argument.PassedSources == nullptr) {
        Fatal("UICommand::Execute: command '" + name + "' param " +
              std::to_string(index + 1) + " needs passed sources");
      }
      continue;
    }
    if (param.Kind == UICommandParamKind::Element) {
      if (argument.Element == nullptr) {
        Fatal("UICommand::Execute: command '" + name + "' param " +
              std::to_string(index + 1) + " needs an element");
      }
      continue;
    }
    if (argument.Source == nullptr ||
        argument.Source->GetValueType() != param.ValueType) {
      Fatal("UICommand::Execute: command '" + name + "' param " +
            std::to_string(index + 1) + " needs a data source of its type");
    }
  }
}
