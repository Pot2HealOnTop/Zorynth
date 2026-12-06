#ifndef __UI_TEXT_FIELD
#define __UI_TEXT_FIELD

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "input/TextInput.h"
#include "ui/UICommandList.h"
#include "ui/UIPanel.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>
#include <cstddef>
#include <string>
#include <string_view>

namespace zorynth {
class UITextField : public UIPanel {
public:
  static constexpr unsigned DefaultCharacterSize = 16;
  static constexpr float DefaultPadding = 4.f;
  static constexpr float CaretWidth = 1.f;
  static constexpr sf::Color DefaultNormalColor{40, 40, 40};
  static constexpr sf::Color DefaultFocusedColor{70, 70, 70};
  static constexpr sf::Color DefaultEditingColor{20, 20, 20};

  UITextField();

  void Describe(FieldVisitor &visitor) override;

  void SetString(std::string_view string);
  const std::string &GetString() const { return m_string; }
  std::string GetTypedString() const;

  void SetFont(const AssetHandle<FontAsset> &font) { m_font = font; }
  const AssetHandle<FontAsset> &GetFont() const { return m_font; }

  void SetCharacterSize(unsigned characterSize);
  unsigned GetCharacterSize() const { return m_characterSize; }

  void SetTextColor(sf::Color color) { m_textColor = color; }
  sf::Color GetTextColor() const { return m_textColor; }

  void StartEditing();
  void Submit();
  void CancelEditing();
  bool IsEditing() const { return m_isEditing; }
  float GetTextOffset() const { return m_textOffset; }
  bool IsCapturingKeyboard() const override { return m_isEditing; }

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;
  void OnFocusGained() override { RefreshBackgroundColor(); }
  void OnFocusLost() override;
  void OnSubmit() override;

private:
  void InsertCharacters(const TextInput &input);
  void ApplyEditKey(TextEditKey key);
  void RefreshBackgroundColor();
  sf::Text BuildText() const;
  sf::FloatRect GetTextRect() const;
  void RefreshTextOffset();

  std::string m_string;
  sf::String m_editedString;
  std::size_t m_cursor = 0;
  bool m_isEditing = false;
  float m_textOffset = 0.f;
  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  sf::Color m_textColor = sf::Color::White;
  float m_padding = DefaultPadding;
  sf::Color m_normalColor = DefaultNormalColor;
  sf::Color m_focusedColor = DefaultFocusedColor;
  sf::Color m_editingColor = DefaultEditingColor;
  UICommandList m_onSubmit;
};
} // namespace zorynth

#endif // __UI_TEXT_FIELD
