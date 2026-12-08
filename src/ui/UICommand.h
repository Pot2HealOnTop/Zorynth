#ifndef __UI_COMMAND
#define __UI_COMMAND

#include "core/Fatal.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "data/ValueDataSource.h"
#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace zorynth {
class UIElement;

enum class UICommandParamKind { Read, Write, Element, Sources };

struct UICommandParam {
  UICommandParamKind Kind = UICommandParamKind::Read;
  DataSourceTypeId ValueType = nullptr;
};

struct UIPassedSources {
  static constexpr int MaxSources = 8;

  std::string_view Names[MaxSources];
  DataSourceBase *Sources[MaxSources]{};
  const DataSourceAccess *Accesses[MaxSources]{};
  int Count = 0;

  void PassTo(UIElement &element) const;
};

struct UICommandArgument {
  DataSourceBase *Source = nullptr;
  UIElement *Element = nullptr;
  const UIPassedSources *PassedSources = nullptr;
};

template <typename T> struct UICommandParamTraits;

template <typename T> struct UICommandParamTraits<const T &> {
  static constexpr UICommandParam Param{UICommandParamKind::Read,
                                        GetDataSourceTypeId<T>()};

  static const T &Get(const UICommandArgument &argument) {
    return static_cast<const DataSource<T> &>(*argument.Source).GetValue();
  }
};

template <typename T> struct UICommandParamTraits<ValueDataSource<T> &> {
  static constexpr UICommandParam Param{UICommandParamKind::Write,
                                        GetDataSourceTypeId<T>()};

  static ValueDataSource<T> &Get(const UICommandArgument &argument) {
    auto *source = dynamic_cast<ValueDataSource<T> *>(argument.Source);
    if (source == nullptr) {
      Fatal("UICommand: a written param is not a value data source");
    }
    return *source;
  }
};

template <> struct UICommandParamTraits<const UIPassedSources &> {
  static constexpr UICommandParam Param{UICommandParamKind::Sources, nullptr};

  static const UIPassedSources &Get(const UICommandArgument &argument) {
    return *argument.PassedSources;
  }
};

template <> struct UICommandParamTraits<UIElement &> {
  static constexpr UICommandParam Param{UICommandParamKind::Element, nullptr};

  static UIElement &Get(const UICommandArgument &argument) {
    return *argument.Element;
  }
};

class UICommand {
public:
  static constexpr int MaxParams = 4;

  UICommand(const UICommand &) = delete;
  UICommand &operator=(const UICommand &) = delete;
  UICommand(UICommand &&) = delete;
  UICommand &operator=(UICommand &&) = delete;

  std::string_view GetName() const { return m_name; }
  int GetParamCount() const { return m_paramCount; }
  const UICommandParam &GetParam(int index) const;
  std::string FormatTemplate() const;
  std::string FormatParamTemplate(int index) const;

  void Execute(const UICommandArgument *arguments, int argumentCount) const;

  static const UICommand *Find(std::string_view name);
  static int GetCount();
  static const UICommand &Get(int index);

protected:
  UICommand(std::string_view name, const UICommandParam *params,
            int paramCount);
  ~UICommand() = default;

  virtual void Run(const UICommandArgument *arguments) const = 0;

private:
  void CheckArguments(const UICommandArgument *arguments,
                      int argumentCount) const;

  std::string_view m_name;
  UICommandParam m_params[MaxParams]{};
  int m_paramCount = 0;
};

template <typename... TParams>
class UICommandRegistration final : public UICommand {
  static_assert(sizeof...(TParams) <= MaxParams, "too many command params");

public:
  using Function = void (*)(TParams...);

  UICommandRegistration(std::string_view name, Function function)
      : UICommand(name, Params, static_cast<int>(sizeof...(TParams))),
        m_function(function) {}

private:
  static constexpr UICommandParam Params[sizeof...(TParams) + 1] = {
      UICommandParamTraits<TParams>::Param..., UICommandParam{}};

  void Run(const UICommandArgument *arguments) const override {
    RunWith(arguments, std::index_sequence_for<TParams...>{});
  }

  template <std::size_t... Index>
  void RunWith(const UICommandArgument *arguments,
               std::index_sequence<Index...>) const {
    m_function(UICommandParamTraits<TParams>::Get(arguments[Index])...);
  }

  Function m_function;
};
} // namespace zorynth

#define UI_COMMAND(name, function, ...)                                        \
  void function(__VA_ARGS__);                                                  \
  const zorynth::UICommandRegistration function##Registration(name, function); \
  void function(__VA_ARGS__)

#endif // __UI_COMMAND
