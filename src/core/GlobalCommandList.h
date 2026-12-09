#ifndef __GLOBAL_COMMAND_LIST
#define __GLOBAL_COMMAND_LIST

#include "core/GlobalCommand.h"
#include "core/Handle.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class CommandQueue;
class DataSourceRegistry;
class ZObject;

class GlobalCommandList {
public:
  static constexpr int MaxCalls = 8;

  GlobalCommandList() = default;
  GlobalCommandList(const GlobalCommandList &) = delete;
  GlobalCommandList &operator=(const GlobalCommandList &) = delete;
  GlobalCommandList(GlobalCommandList &&) = delete;
  GlobalCommandList &operator=(GlobalCommandList &&) = delete;
  ~GlobalCommandList() { Unbind(); }

  void Clear();
  void AddCall(const GlobalCommand &command);
  void AddValueParam(std::unique_ptr<DataSourceBase> value);
  void AddSourceParam(std::string_view sourceName);
  void AddContextParam();

  int GetCallCount() const { return m_callCount; }
  bool IsEmpty() const { return m_callCount == 0; }

  void Bind(DataSourceRegistry &registry);
  void Unbind();
  bool IsBound() const { return m_isBound; }
  void Enqueue(CommandQueue &queue, Handle<ZObject> owner) const;

private:
  struct Param {
    std::unique_ptr<DataSourceBase> Value;
    std::string SourceName;
    DataSourceAccess SourceAccess;
    bool IsContext = false;
  };

  struct Call {
    const GlobalCommand *Command = nullptr;
    Param Params[GlobalCommand::MaxParams];
    int ParamCount = 0;
  };

  Param &AddParam();
  static GlobalCommandArgument CreateArgument(const Param &param);

  Call m_calls[MaxCalls];
  int m_callCount = 0;
  bool m_isBound = false;
};
} // namespace zorynth

#endif // __GLOBAL_COMMAND_LIST
