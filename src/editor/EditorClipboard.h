#ifndef __EDITOR_CLIPBOARD
#define __EDITOR_CLIPBOARD

#include "yaml/YamlNode.h"
#include <string>
#include <string_view>

namespace zorynth {
void CopyToClipboard(std::string_view text);
std::string ReadClipboard();
std::string FormatCopyKey(std::string_view base, int number);
std::string FindFreeKey(YamlNode mapping, std::string_view base);
} // namespace zorynth

#endif // __EDITOR_CLIPBOARD
