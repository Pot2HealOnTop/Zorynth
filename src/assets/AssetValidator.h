#ifndef __ASSET_VALIDATOR
#define __ASSET_VALIDATOR

#include <string_view>

namespace zorynth {
class AssetValidator {
public:
  static int ValidateCatalog();
  static void ValidateScene(std::string_view path);
};
} // namespace zorynth

#endif // __ASSET_VALIDATOR
