#include "core/TextSearch.h"
#include <cctype>
#include <cstddef>

namespace {
char ToLower(char character) {
  return static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
}
} // namespace

bool zorynth::ContainsIgnoringCase(std::string_view text,
                                   std::string_view pattern) {
  if (pattern.size() > text.size()) {
    return false;
  }
  for (std::size_t start = 0; start + pattern.size() <= text.size(); start++) {
    std::size_t matched = 0;
    while (matched < pattern.size() &&
           ToLower(text[start + matched]) == ToLower(pattern[matched])) {
      matched++;
    }
    if (matched == pattern.size()) {
      return true;
    }
  }
  return false;
}
