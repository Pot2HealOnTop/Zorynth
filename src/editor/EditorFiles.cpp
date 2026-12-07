#include "editor/EditorFiles.h"
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string_view>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
#ifdef _WIN32
constexpr char ShellQuote = '"';

std::FILE *OpenPipe(const char *command) { return _popen(command, "r"); }

int ClosePipe(std::FILE *process) { return _pclose(process); }

std::filesystem::path FindCurrentExecutable(std::error_code &error) {
  wchar_t buffer[MAX_PATH];
  const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
  if (length == 0 || length >= MAX_PATH) {
    error = std::make_error_code(std::errc::filename_too_long);
    return {};
  }
  return std::filesystem::path(buffer, buffer + length);
}
#else
constexpr std::string_view CurrentExecutable = "/proc/self/exe";
constexpr char ShellQuote = '\'';

std::FILE *OpenPipe(const char *command) { return popen(command, "r"); }

int ClosePipe(std::FILE *process) { return pclose(process); }

std::filesystem::path FindCurrentExecutable(std::error_code &error) {
  return std::filesystem::read_symlink(CurrentExecutable, error);
}
#endif

constexpr std::string_view ValidationArguments = " --validate 2>&1";
constexpr std::string_view SceneValidationOption = " --validate-scene ";
constexpr std::string_view ErrorRedirection = " 2>&1";
constexpr std::string_view FatalMarker = "FATAL: ";
constexpr std::size_t ReadChunkSize = 4096;

std::string ExtractFatalMessage(const std::string &output) {
  const std::size_t start = output.find(FatalMarker);
  if (start == std::string::npos) {
    return output.empty() ? "validation impossible" : output;
  }
  const std::size_t messageStart = start + FatalMarker.size();
  return output.substr(messageStart,
                       output.find('\n', messageStart) - messageStart);
}

bool RunValidation(std::string_view arguments, std::string &error) {
  std::error_code readError;
  const std::filesystem::path executable = FindCurrentExecutable(readError);
  if (readError) {
    error = "validation impossible : binaire introuvable";
    return false;
  }
  const std::string command =
      ShellQuote + executable.string() + ShellQuote + std::string(arguments);
  std::FILE *process = OpenPipe(command.c_str());
  if (process == nullptr) {
    error = "validation impossible";
    return false;
  }
  std::string output;
  char buffer[ReadChunkSize];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, ReadChunkSize, process)) > 0) {
    output.append(buffer, count);
  }
  if (ClosePipe(process) == 0) {
    return true;
  }
  error = ExtractFatalMessage(output);
  return false;
}
} // namespace

bool zorynth::ReadFile(const std::string &path, std::string &content) {
  std::FILE *file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  content.clear();
  char buffer[ReadChunkSize];
  std::size_t count = 0;
  while ((count = std::fread(buffer, 1, ReadChunkSize, file)) > 0) {
    content.append(buffer, count);
  }
  const bool isRead = std::ferror(file) == 0;
  std::fclose(file);
  return isRead;
}

bool zorynth::WriteFile(const std::string &path, const std::string &content) {
  std::FILE *file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return false;
  }
  const bool isWritten =
      std::fwrite(content.data(), 1, content.size(), file) == content.size();
  return std::fclose(file) == 0 && isWritten;
}

bool zorynth::ValidateAssets(std::string &error) {
  return RunValidation(ValidationArguments, error);
}

bool zorynth::ValidateScene(const std::string &path, std::string &error) {
  const std::string arguments = std::string(SceneValidationOption) +
                                ShellQuote + path + ShellQuote +
                                std::string(ErrorRedirection);
  return RunValidation(arguments, error);
}
