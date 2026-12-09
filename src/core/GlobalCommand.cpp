#include "core/GlobalCommand.h"
#include <string>

namespace {
constexpr int MaxCommands = 64;

struct CommandTable {
  const zorynth::GlobalCommand *Commands[MaxCommands]{};
  int Count = 0;
};

CommandTable &GetTable() {
  static CommandTable table;
  return table;
}
} // namespace

zorynth::GlobalCommand::GlobalCommand(std::string_view name,
                                      const GlobalCommandParam *params,
                                      int paramCount)
    : m_name(name), m_paramCount(paramCount) {
  if (paramCount < 0 || paramCount > MaxParams) {
    Fatal("GlobalCommand: command '" + std::string(name) +
          "' has an invalid param count");
  }
  for (int index = 0; index < paramCount; index++) {
    m_params[index] = params[index];
  }
  if (Find(name) != nullptr) {
    Fatal("GlobalCommand: command '" + std::string(name) +
          "' is registered twice");
  }
  CommandTable &table = GetTable();
  if (table.Count >= MaxCommands) {
    Fatal("GlobalCommand: too many commands, cannot add '" + std::string(name) +
          "'");
  }
  table.Commands[table.Count] = this;
  table.Count++;
}

const zorynth::GlobalCommandParam &
zorynth::GlobalCommand::GetParam(int index) const {
  if (index < 0 || index >= m_paramCount) {
    Fatal("GlobalCommand::GetParam: index out of range");
  }
  return m_params[index];
}

void zorynth::GlobalCommand::Execute(const CommandContext &context,
                                     const GlobalCommandArgument *arguments,
                                     int argumentCount) const {
  CheckArguments(arguments, argumentCount);
  Run(context, arguments);
}

const zorynth::GlobalCommand *
zorynth::GlobalCommand::Find(std::string_view name) {
  const CommandTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Commands[index]->GetName() == name) {
      return table.Commands[index];
    }
  }
  return nullptr;
}

int zorynth::GlobalCommand::GetCount() { return GetTable().Count; }

const zorynth::GlobalCommand &zorynth::GlobalCommand::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("GlobalCommand::Get: index out of range");
  }
  return *GetTable().Commands[index];
}

void zorynth::GlobalCommand::CheckArguments(
    const GlobalCommandArgument *arguments, int argumentCount) const {
  const std::string name(m_name);
  if (argumentCount != m_paramCount) {
    Fatal("GlobalCommand::Execute: command '" + name + "' expects " +
          std::to_string(m_paramCount) + " params, got " +
          std::to_string(argumentCount));
  }
  for (int index = 0; index < argumentCount; index++) {
    const GlobalCommandParam &param = m_params[index];
    if (param.Kind == GlobalCommandParamKind::Context) {
      continue;
    }
    const DataSourceBase *source = arguments[index].Source;
    if (source == nullptr || source->GetValueType() != param.ValueType) {
      Fatal("GlobalCommand::Execute: command '" + name + "' param " +
            std::to_string(index + 1) + " needs a data source of its type");
    }
  }
}
