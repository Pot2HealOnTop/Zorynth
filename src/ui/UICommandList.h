#ifndef __UI_COMMAND_LIST
#define __UI_COMMAND_LIST

#include "core/Handle.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "ui/UICommand.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class DataSourceRegistry;
class UIElement;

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

  int GetCallCount() const { return m_callCount; }
  bool IsEmpty() const { return m_callCount == 0; }

  void Bind(DataSourceRegistry &registry, UIElement &self);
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
  };

  struct Call {
    const UICommand *Command = nullptr;
    Param Params[UICommand::MaxParams];
    int ParamCount = 0;
  };

  Param &AddParam();
  void BindParam(Param &param, DataSourceRegistry &registry, UIElement &self);
  static Handle<UIElement> FindElement(UIElement &self,
                                       std::string_view elementName);

  Call m_calls[MaxCalls];
  int m_callCount = 0;
  bool m_isBound = false;
};
} // namespace zorynth

#endif // __UI_COMMAND_LIST
