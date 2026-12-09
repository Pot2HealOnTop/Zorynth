#ifndef __UI_TEXT
#define __UI_TEXT

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "assets/TextScroll.h"
#include "data/BindableValue.h"
#include "data/DataSourceHandle.h"
#include "ui/UIElement.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <string>
#include <string_view>

namespace zorynth {
class UIText : public UIElement {
public:
  static constexpr unsigned DefaultCharacterSize = 16;

  void Describe(FieldVisitor &visitor) override;
  float MeasureContentWidth() const override;

  void SetString(std::string_view string) { m_string = string; }
  const std::string &GetString() const { return m_string; }

  void BindString(const DataSourceHandle<std::string> &string);
  void BindString(DataSource<std::string> &string);
  void UnbindString() { m_stringValue.Unbind(); }
  bool IsStringBound() const { return m_stringValue.IsBound(); }

  void SetFont(const AssetHandle<FontAsset> &font) { m_font = font; }
  const AssetHandle<FontAsset> &GetFont() const { return m_font; }

  void SetCharacterSize(unsigned characterSize);
  unsigned GetCharacterSize() const { return m_characterSize; }

  void SetColor(sf::Color color) { m_color = color; }
  sf::Color GetColor() const { return m_color; }

  void SetAlignment(sf::Vector2f alignment) { m_alignment = alignment; }
  sf::Vector2f GetAlignment() const { return m_alignment; }

  void SetWrapping(bool isWrapping) { m_isWrapping = isWrapping; }
  bool IsWrapping() const { return m_isWrapping; }

  void SetScroll(const AssetHandle<TextScrollAsset> &scroll) {
    m_scroll = scroll;
  }
  const AssetHandle<TextScrollAsset> &GetScroll() const { return m_scroll; }

protected:
  sf::Vector2f ComputeContentSize() const override;
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  bool HasText() const;
  sf::Text MakeText() const;
  sf::Vector2f MeasureOverflow() const;
  void UpdateScroll(sf::Time elapsed);

  std::string m_string;
  BindableValue<std::string> m_stringValue;
  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  sf::Color m_color = sf::Color::White;
  sf::Vector2f m_alignment{0.f, 0.f};
  bool m_isWrapping = false;
  AssetHandle<TextScrollAsset> m_scroll;
  sf::Time m_scrollTime = sf::Time::Zero;
  float m_scrollDistance = 0.f;
};
} // namespace zorynth

#endif // __UI_TEXT
