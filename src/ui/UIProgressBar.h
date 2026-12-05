#ifndef __UI_PROGRESS_BAR
#define __UI_PROGRESS_BAR

#include "ui/UIElement.h"
#include <SFML/Graphics/Color.hpp>

namespace zorynth {
class UIProgressBar : public UIElement {
public:
  void Describe(FieldVisitor &visitor) override;

  void SetProgress(float progress);
  float GetProgress() const { return m_progress; }

  void SetBackgroundColor(sf::Color color) { m_backgroundColor = color; }
  sf::Color GetBackgroundColor() const { return m_backgroundColor; }

  void SetFillColor(sf::Color color) { m_fillColor = color; }
  sf::Color GetFillColor() const { return m_fillColor; }

  sf::FloatRect GetFillRect() const;

protected:
  void DrawSelf(sf::RenderTarget &target,
                sf::RenderStates states) const override;

private:
  float m_progress = 0.f;
  sf::Color m_backgroundColor = sf::Color::Black;
  sf::Color m_fillColor = sf::Color::White;
};
} // namespace zorynth

#endif // __UI_PROGRESS_BAR
