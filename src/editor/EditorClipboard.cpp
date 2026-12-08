#include "editor/EditorClipboard.h"
#include "core/Fatal.h"
#include <SFML/System/String.hpp>
#include <SFML/Window/Clipboard.hpp>

namespace {
constexpr std::string_view CopySuffix = "_copie";
constexpr int MaxCopyNumber = 1000;
} // namespace

void zorynth::CopyToClipboard(std::string_view text) {
  sf::Clipboard::setString(sf::String::fromUtf8(text.begin(), text.end()));
}

std::string zorynth::ReadClipboard() {
  const sf::U8String text = sf::Clipboard::getString().toUtf8();
  return std::string(text.begin(), text.end());
}

std::string zorynth::FindFreeKey(YamlNode mapping, std::string_view base) {
  const std::string copy = std::string(base) + std::string(CopySuffix);
  if (!mapping.IsValid() || !mapping.Find(copy).IsValid()) {
    return copy;
  }
  for (int number = 2; number < MaxCopyNumber; number++) {
    const std::string numbered = copy + "_" + std::to_string(number);
    if (!mapping.Find(numbered).IsValid()) {
      return numbered;
    }
  }
  Fatal("FindFreeKey: no free key for '" + std::string(base) + "'");
}
