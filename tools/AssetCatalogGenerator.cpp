#include "assets/AssetKey.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {
constexpr std::size_t MaxTags = 32;

struct AssetType {
  std::string_view ClassName;
  std::string_view Header;
  std::string_view Suffix;
  std::string_view ListName;
  std::vector<std::string_view> Extensions;
  std::string_view Folder = "";
};

const AssetType AssetTypes[] = {
    {"TextureAsset",
     "",
     "Texture",
     "Textures",
     {".png", ".jpg", ".jpeg", ".bmp", ".tga"}},
    {"ShaderAsset", "", "Shader", "Shaders", {".frag", ".vert"}},
    {"FontAsset", "", "Font", "Fonts", {".ttf", ".otf"}},
    {"SoundAsset", "", "Sound", "Sounds", {".wav", ".mp3", ".ogg"}, "sfx"},
    {"MusicAsset", "", "Music", "Musics", {".wav", ".mp3", ".ogg"}, "music"},
    {"EntityAsset", "", "Entity", "Entities", {".entity.yaml"}},
    {"SceneAsset", "", "Scene", "Scenes", {".scene.yaml"}},
    {"UIAsset", "", "UI", "UIs", {".ui.yaml"}},
    {"DataSourcesAsset", "", "Sources", "DataSourceAssets", {".sources.yaml"}},
    {"DataAsset<Animation>",
     "assets/Animation.h",
     "Animation",
     "Animations",
     {".animation.yaml"}},
    {"DataAsset<CameraShake>",
     "assets/CameraShake.h",
     "CameraShake",
     "CameraShakes",
     {".camera_shake.yaml"}},
    {"DataAsset<EntityWave>",
     "assets/EntityWave.h",
     "EntityWave",
     "EntityWaves",
     {".wave.yaml"}},
    {"DataAsset<ParticleEffect>",
     "assets/ParticleEffect.h",
     "ParticleEffect",
     "ParticleEffects",
     {".particle.yaml"}},
    {"DataAsset<Skill>", "assets/Skill.h", "Skill", "Skills", {".skill.yaml"}},
    {"DataAsset<SkillPool>",
     "assets/SkillPool.h",
     "SkillPool",
     "SkillPools",
     {".skill_pool.yaml"}},
    {"DataAsset<TextScroll>",
     "assets/TextScroll.h",
     "TextScroll",
     "TextScrolls",
     {".text_scroll.yaml"}},
};

const AssetType &TextureType = AssetTypes[0];

constexpr std::string_view YamlExtension = ".yaml";
constexpr std::string_view TextureSettingsExtension = ".texture.yaml";

struct FileType {
  const AssetType *Type = nullptr;
  std::size_t ExtensionLength = 0;
};

struct Entry {
  const AssetType *Type = nullptr;
  std::string Path;
  std::string Name;
  std::string Identifier;
  std::vector<std::string> Tags;
};

[[noreturn]] void Fail(const std::string &message) {
  std::fprintf(stderr, "asset catalog: error: %s\n", message.c_str());
  std::exit(EXIT_FAILURE);
}

std::string ToAscii(const fs::path &path) {
  const std::u8string text = path.generic_u8string();
  std::string result;
  for (const char8_t character : text) {
    if (character >= 0x80) {
      Fail("non ASCII character in asset path: " +
           std::string(text.begin(), text.end()));
    }
    result += static_cast<char>(character);
  }
  return result;
}

std::string ToLower(std::string text) {
  for (char &character : text) {
    if (character >= 'A' && character <= 'Z') {
      character = static_cast<char>(character - 'A' + 'a');
    }
  }
  return text;
}

bool IsWordSeparator(char character) {
  return character == '_' || character == '-' || character == '.' ||
         character == '/';
}

std::string ToPascalCase(std::string_view text) {
  std::string result;
  bool isWordStart = true;
  for (const char character : text) {
    if (IsWordSeparator(character)) {
      isWordStart = true;
      continue;
    }
    result += isWordStart && character >= 'a' && character <= 'z'
                  ? static_cast<char>(character - 'a' + 'A')
                  : character;
    isWordStart = false;
  }
  return result;
}

std::string ToSnakeCase(std::string_view text) {
  std::string result(text);
  std::replace_if(result.begin(), result.end(), IsWordSeparator, '_');
  return result;
}

std::string ToIdentifier(std::string_view text, std::string_view path) {
  const std::string identifier = ToPascalCase(text);
  if (identifier.empty() || !(identifier[0] >= 'A' && identifier[0] <= 'Z')) {
    Fail("asset file and folder names must start with a letter: " +
         std::string(path));
  }
  return identifier;
}

bool IsInTypeFolder(const AssetType &type, const fs::path &relative) {
  return type.Folder.empty() ||
         (relative.has_parent_path() &&
          ToAscii(*relative.begin()) == std::string(type.Folder));
}

FileType FindType(const std::string &fileName, const fs::path &relative) {
  for (const AssetType &type : AssetTypes) {
    if (!IsInTypeFolder(type, relative)) {
      continue;
    }
    for (const std::string_view extension : type.Extensions) {
      if (fileName.size() > extension.size() && fileName.ends_with(extension)) {
        return {&type, extension.size()};
      }
    }
  }
  return {};
}

Entry MakeEntry(const FileType &fileType, const fs::path &root,
                const fs::path &file) {
  const AssetType &type = *fileType.Type;
  const std::string relative = ToAscii(file.lexically_relative(root));
  Entry entry;
  entry.Type = &type;
  entry.Path = ToAscii(root) + "/" + relative;
  if (!zorynth::IsCanonicalAssetPath(entry.Path)) {
    Fail("asset path must be lowercase letters, digits, '_', '-' or '.': " +
         entry.Path);
  }

  const std::string stem =
      relative.substr(0, relative.size() - fileType.ExtensionLength);
  entry.Name = ToSnakeCase(stem);
  entry.Identifier = ToIdentifier(stem, entry.Path) + std::string(type.Suffix);

  const fs::path folders = fs::path(relative).parent_path();
  for (const fs::path &folder : folders) {
    entry.Tags.push_back(ToIdentifier(ToAscii(folder), entry.Path));
  }
  return entry;
}

bool HasTexture(const fs::path &settings, const std::string &fileName) {
  const std::string stem =
      fileName.substr(0, fileName.size() - TextureSettingsExtension.size());
  for (const std::string_view extension : TextureType.Extensions) {
    std::error_code error;
    const fs::path texture =
        settings.parent_path() / (stem + std::string(extension));
    if (fs::is_regular_file(texture, error)) {
      return true;
    }
  }
  return false;
}

void CheckTextureSettings(const fs::path &settings,
                          const std::string &fileName) {
  if (!HasTexture(settings, fileName)) {
    Fail("texture settings without a texture of the same name: " +
         ToAscii(settings));
  }
}

void ScanFolder(const fs::path &root, std::vector<Entry> &entries) {
  std::error_code error;
  if (!fs::is_directory(root, error)) {
    Fail("asset folder not found: " + root.string());
  }

  for (const fs::directory_entry &file :
       fs::recursive_directory_iterator(root)) {
    if (!file.is_regular_file()) {
      continue;
    }
    const std::string fileName = ToLower(ToAscii(file.path().filename()));
    const FileType type =
        FindType(fileName, file.path().lexically_relative(root));
    if (type.Type != nullptr) {
      entries.push_back(MakeEntry(type, root, file.path()));
    } else if (fileName.ends_with(TextureSettingsExtension)) {
      CheckTextureSettings(file.path(), fileName);
    } else if (fileName.ends_with(YamlExtension)) {
      Fail("unknown yaml asset type, expected name.type.yaml: " +
           ToAscii(file.path()));
    }
  }
}

void CheckEntries(std::vector<Entry> &entries) {
  std::sort(entries.begin(), entries.end(),
            [](const Entry &a, const Entry &b) { return a.Path < b.Path; });

  std::map<std::string, std::string> identifiers;
  for (const Entry &entry : entries) {
    const auto [existing, isNew] =
        identifiers.emplace(entry.Identifier, entry.Path);
    if (!isNew) {
      Fail("assets " + existing->second + " and " + entry.Path +
           " get the same name " + entry.Identifier);
    }
  }
}

std::string Generate(const std::vector<Entry> &entries) {
  std::set<std::string> tags;
  for (const Entry &entry : entries) {
    tags.insert(entry.Tags.begin(), entry.Tags.end());
  }
  if (tags.size() > MaxTags) {
    Fail("too many asset folders used as tags (max " +
         std::to_string(MaxTags) + ")");
  }

  std::ostringstream out;
  out << "#ifndef __GENERATED_ASSET_CATALOG\n"
         "#define __GENERATED_ASSET_CATALOG\n"
         "\n"
         "#include \"assets/AssetDeclaration.h\"\n";
  for (const AssetType &type : AssetTypes) {
    if (!type.Header.empty()) {
      out << "#include \"" << type.Header << "\"\n";
    }
  }
  out << "#include <array>\n"
         "#include <cstdint>\n"
         "\n"
         "namespace zorynth {\n";
  for (const AssetType &type : AssetTypes) {
    if (type.Header.empty()) {
      out << "class " << type.ClassName << ";\n";
    }
  }
  out << "\n"
         "enum class AssetTag : std::uint8_t {\n";
  for (const std::string &tag : tags) {
    out << "  " << tag << ",\n";
  }
  out << "};\n"
         "\n"
         "constexpr std::uint32_t ToMask(AssetTag tag) {\n"
         "  return 1u << static_cast<int>(tag);\n"
         "}\n"
         "\n"
         "constexpr bool HasTag(std::uint32_t tags, AssetTag tag) {\n"
         "  return (tags & ToMask(tag)) != 0;\n"
         "}\n"
         "\n"
         "namespace catalog {\n";

  for (const Entry &entry : entries) {
    out << "inline constexpr AssetDeclaration<" << entry.Type->ClassName
        << "> " << entry.Identifier << "{\n    \"" << entry.Path << "\", \""
        << entry.Name << "\"";
    for (std::size_t index = 0; index < entry.Tags.size(); index++) {
      out << (index == 0 ? ", " : " | ") << "ToMask(AssetTag::"
          << entry.Tags[index] << ")";
    }
    out << "};\n";
  }

  for (const AssetType &type : AssetTypes) {
    std::vector<const Entry *> ofType;
    for (const Entry &entry : entries) {
      if (entry.Type == &type) {
        ofType.push_back(&entry);
      }
    }
    out << "\n"
           "inline constexpr std::array<const AssetDeclaration<"
        << type.ClassName << "> *, " << ofType.size() << "> "
        << type.ListName << "{\n";
    for (const Entry *entry : ofType) {
      out << "    &" << entry->Identifier << ",\n";
    }
    out << "};\n";
  }

  out << "} // namespace catalog\n"
         "} // namespace zorynth\n"
         "\n"
         "#endif // __GENERATED_ASSET_CATALOG\n";
  return out.str();
}

std::string ReadFile(const fs::path &path) {
  std::ifstream file(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(file),
                     std::istreambuf_iterator<char>());
}

void WriteIfChanged(const fs::path &path, const std::string &content) {
  if (fs::exists(path) && ReadFile(path) == content) {
    return;
  }
  if (path.has_parent_path()) {
    fs::create_directories(path.parent_path());
  }
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  file << content;
  if (!file) {
    Fail("cannot write " + path.string());
  }
  std::printf("asset catalog: %s updated\n", path.generic_string().c_str());
}
} // namespace

int main(int argc, char **argv) {
  if (argc < 3) {
    Fail("usage: AssetCatalogGenerator <output header> <asset folder>...");
  }
  try {
    std::vector<Entry> entries;
    for (int index = 2; index < argc; index++) {
      fs::path root = fs::path(argv[index]).lexically_normal();
      if (!root.has_filename()) {
        root = root.parent_path();
      }
      ScanFolder(root, entries);
    }
    CheckEntries(entries);
    WriteIfChanged(argv[1], Generate(entries));
  } catch (const fs::filesystem_error &error) {
    Fail(error.what());
  }
  return EXIT_SUCCESS;
}
