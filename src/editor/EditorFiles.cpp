#include "editor/EditorFiles.h"
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string_view>
#include <system_error>

namespace {
constexpr std::string_view CurrentExecutable = "/proc/self/exe";
constexpr std::string_view ValidationArguments = " --validate 2>&1";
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
  std::error_code readError;
  const std::filesystem::path executable =
      std::filesystem::read_symlink(CurrentExecutable, readError);
  if (readError) {
    error = "validation impossible : binaire introuvable";
    return false;
  }
  const std::string command =
      "'" + executable.string() + "'" + std::string(ValidationArguments);
  std::FILE *process = popen(command.c_str(), "r");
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
  if (pclose(process) == 0) {
    return true;
  }
  error = ExtractFatalMessage(output);
  return false;
}
