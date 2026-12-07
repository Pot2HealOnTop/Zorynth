#ifndef __TEXT_SEARCH
#define __TEXT_SEARCH

#include <string_view>

namespace zorynth {
bool ContainsIgnoringCase(std::string_view text, std::string_view pattern);
} // namespace zorynth

#endif // __TEXT_SEARCH
