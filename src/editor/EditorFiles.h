#ifndef __EDITOR_FILES
#define __EDITOR_FILES

#include <string>

namespace zorynth {
bool ReadFile(const std::string &path, std::string &content);
bool WriteFile(const std::string &path, const std::string &content);
bool ValidateAssets(std::string &error);
bool ValidateScene(const std::string &path, std::string &error);
} // namespace zorynth

#endif // __EDITOR_FILES
