#ifndef __FIELD_VISITOR
#define __FIELD_VISITOR

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <string_view>
#include <type_traits>

namespace zorynth {
template <typename E> struct EnumName {
  std::string_view Name;
  E Value;
};

class FieldVisitor {
public:
  virtual ~FieldVisitor() = default;

  virtual void Field(std::string_view name, bool &value) = 0;
  virtual void Field(std::string_view name, int &value) = 0;
  virtual void Field(std::string_view name, float &value) = 0;
  virtual void Field(std::string_view name, sf::Vector2f &value) = 0;
  virtual void Field(std::string_view name, sf::Vector2i &value) = 0;
  virtual void Field(std::string_view name, sf::Angle &value) = 0;
  virtual void Field(std::string_view name, sf::Time &value) = 0;
  virtual void Field(std::string_view name, sf::Color &value) = 0;
  virtual void Field(std::string_view name, sf::IntRect &value) = 0;

  template <typename E, std::size_t Count>
    requires std::is_enum_v<E>
  void Field(std::string_view name, E &value,
             const EnumName<E> (&enumNames)[Count]) {
    std::string_view names[Count];
    int index = -1;
    for (std::size_t entry = 0; entry < Count; entry++) {
      names[entry] = enumNames[entry].Name;
      if (enumNames[entry].Value == value) {
        index = static_cast<int>(entry);
      }
    }
    EnumField(name, index, names, static_cast<int>(Count));
    if (index >= 0) {
      value = enumNames[index].Value;
    }
  }

protected:
  virtual void EnumField(std::string_view name, int &index,
                         const std::string_view *names, int count) = 0;
};
} // namespace zorynth

#endif // __FIELD_VISITOR
