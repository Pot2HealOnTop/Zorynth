#ifndef __GLOBAL_COMMAND
#define __GLOBAL_COMMAND

#include "core/Fatal.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/ValueDataSource.h"
#include <cstddef>
#include <string_view>
#include <utility>

namespace zorynth {
class AssetManager;
class DataSourceRegistry;
class SceneLoader;
class UIRoot;
class World;

struct CommandContext {
  World &CurrentWorld;
  UIRoot &UI;
  SceneLoader &Scenes;
  AssetManager &Assets;
  DataSourceRegistry &DataSources;
};

enum class GlobalCommandParamKind { Read, Write, Context };

struct GlobalCommandParam {
  GlobalCommandParamKind Kind = GlobalCommandParamKind::Read;
  DataSourceTypeId ValueType = nullptr;
};

struct GlobalCommandArgument {
  DataSourceBase *Source = nullptr;
};

template <typename T> struct GlobalCommandParamTraits;

template <typename T> struct GlobalCommandParamTraits<const T &> {
  static constexpr GlobalCommandParam Param{GlobalCommandParamKind::Read,
                                            GetDataSourceTypeId<T>()};

  static const T &Get(const GlobalCommandArgument &argument,
                      const CommandContext &) {
    return static_cast<const DataSource<T> &>(*argument.Source).GetValue();
  }
};

template <typename T> struct GlobalCommandParamTraits<ValueDataSource<T> &> {
  static constexpr GlobalCommandParam Param{GlobalCommandParamKind::Write,
                                            GetDataSourceTypeId<T>()};

  static ValueDataSource<T> &Get(const GlobalCommandArgument &argument,
                                 const CommandContext &) {
    auto *source = dynamic_cast<ValueDataSource<T> *>(argument.Source);
    if (source == nullptr) {
      Fatal("GlobalCommand: a written param is not a value data source");
    }
    return *source;
  }
};

template <> struct GlobalCommandParamTraits<const CommandContext &> {
  static constexpr GlobalCommandParam Param{GlobalCommandParamKind::Context,
                                            nullptr};

  static const CommandContext &Get(const GlobalCommandArgument &,
                                   const CommandContext &context) {
    return context;
  }
};

class GlobalCommand {
public:
  static constexpr int MaxParams = 4;

  GlobalCommand(const GlobalCommand &) = delete;
  GlobalCommand &operator=(const GlobalCommand &) = delete;
  GlobalCommand(GlobalCommand &&) = delete;
  GlobalCommand &operator=(GlobalCommand &&) = delete;

  std::string_view GetName() const { return m_name; }
  int GetParamCount() const { return m_paramCount; }
  const GlobalCommandParam &GetParam(int index) const;

  void Execute(const CommandContext &context,
               const GlobalCommandArgument *arguments, int argumentCount) const;

  static const GlobalCommand *Find(std::string_view name);
  static int GetCount();
  static const GlobalCommand &Get(int index);

protected:
  GlobalCommand(std::string_view name, const GlobalCommandParam *params,
                int paramCount);
  ~GlobalCommand() = default;

  virtual void Run(const CommandContext &context,
                   const GlobalCommandArgument *arguments) const = 0;

private:
  void CheckArguments(const GlobalCommandArgument *arguments,
                      int argumentCount) const;

  std::string_view m_name;
  GlobalCommandParam m_params[MaxParams]{};
  int m_paramCount = 0;
};

template <typename... TParams>
class GlobalCommandRegistration final : public GlobalCommand {
  static_assert(sizeof...(TParams) <= MaxParams, "too many command params");

public:
  using Function = void (*)(TParams...);

  GlobalCommandRegistration(std::string_view name, Function function)
      : GlobalCommand(name, Params, static_cast<int>(sizeof...(TParams))),
        m_function(function) {}

private:
  static constexpr GlobalCommandParam Params[sizeof...(TParams) + 1] = {
      GlobalCommandParamTraits<TParams>::Param..., GlobalCommandParam{}};

  void Run(const CommandContext &context,
           const GlobalCommandArgument *arguments) const override {
    RunWith(context, arguments, std::index_sequence_for<TParams...>{});
  }

  template <std::size_t... Index>
  void RunWith([[maybe_unused]] const CommandContext &context,
               [[maybe_unused]] const GlobalCommandArgument *arguments,
               std::index_sequence<Index...>) const {
    m_function(
        GlobalCommandParamTraits<TParams>::Get(arguments[Index], context)...);
  }

  Function m_function;
};
} // namespace zorynth

#define GLOBAL_COMMAND(name, function, ...)                                    \
  void function(__VA_ARGS__);                                                  \
  const zorynth::GlobalCommandRegistration function##Registration(name,        \
                                                                  function);   \
  void function(__VA_ARGS__)

#endif // __GLOBAL_COMMAND
