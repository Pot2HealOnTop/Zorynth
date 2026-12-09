#ifndef __UI_COMMAND_LIST
#define __UI_COMMAND_LIST

#include "core/GlobalCommandList.h"
#include "core/Handle.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "ui/UICommand.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class CommandQueue;
class DataSourceRegistry;
struct GameContext;
class UIElement;
class ZObject;

class UICommandList {
public:
  static constexpr int MaxCalls = 8;
  static constexpr std::string_view SelfReference = "self";

  UICommandList() = default;
  UICommandList(const UICommandList &) = delete;
  UICommandList &operator=(const UICommandList &) = delete;
  UICommandList(UICommandList &&) = delete;
  UICommandList &operator=(UICommandList &&) = delete;
  ~UICommandList() { Unbind(); }

  void Clear();
  void AddCall(const UICommand &command);
  void AddValueParam(std::unique_ptr<DataSourceBase> value);
  void AddSourceParam(std::string_view sourceName);
  void AddElementParam(std::string_view elementName);
  void AddSourcesParam();
  void AddPassedSource(std::string_view name, std::string_view sourceName);

  int GetCallCount() const {
    return m_callCount + m_globalCalls.GetCallCount();
  }
  bool IsEmpty() const { return GetCallCount() == 0; }
  GlobalCommandList &GetGlobalCalls() { return m_globalCalls; }

  void Bind(const GameContext &context, UIElement &self);
  void Unbind();
  bool IsBound() const { return m_isBound; }
  void Execute() const;

private:
  struct Param {
    std::unique_ptr<DataSourceBase> Value;
    std::string SourceName;
    std::string ElementName;
    DataSourceAccess SourceAccess;
    UICommandArgument Argument;
    Handle<UIElement> Element;
    bool IsPassedSources = false;
    int FirstPassed = 0;
    int PassedCount = 0;
  };

  struct PassedSource {
    std::string Name;
    std::string SourceName;
    DataSourceBase *Source = nullptr;
    DataSourceAccess Access;
  };

  struct Call {
    const UICommand *Command = nullptr;
    Param Params[UICommand::MaxParams];
    int ParamCount = 0;
  };

  Param &AddParam();
  void BindParam(Param &param, DataSourceRegistry &registry, UIElement &self);
  static Handle<ZObject> FindGlobalCallOwner(UIElement &self);
  static Handle<UIElement> FindElement(UIElement &self,
                                       std::string_view elementName);
  void FillPassedSources(const Param &param, UIPassedSources &sources) const;

  Call m_calls[MaxCalls];
  int m_callCount = 0;
  PassedSource m_passed[UIPassedSources::MaxSources];
  int m_passedCount = 0;
  GlobalCommandList m_globalCalls;
  CommandQueue *m_commands = nullptr;
  Handle<ZObject> m_globalCallOwner;
  bool m_isBound = false;
};
} // namespace zorynth

#endif // __UI_COMMAND_LIST
