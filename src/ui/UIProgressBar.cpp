#include "ui/UIProgressBar.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace {
const zorynth::UIElementRegistration<zorynth::UIProgressBar>
    Registration("UIProgressBar");

constexpr zorynth::EnumName<zorynth::UIFillDirection> FillDirectionNames[] = {
    {"left_to_right", zorynth::UIFillDirection::LeftToRight},
    {"right_to_left", zorynth::UIFillDirection::RightToLeft},
    {"bottom_to_top", zorynth::UIFillDirection::BottomToTop},
    {"top_to_bottom", zorynth::UIFillDirection::TopToBottom},
};

float ClampProgress(float progress) {
  if (!(progress >= 0.f)) {
    return 0.f;
  }
  return progress <= 1.f ? progress : 1.f;
}

void DrawRect(sf::RenderTarget &target, sf::RenderStates states,
              sf::FloatRect rect, sf::Color color) {
  sf::RectangleShape shape(rect.size);
  shape.setPosition(rect.position);
  shape.setFillColor(color);
  target.draw(shape, states);
}
} // namespace

void zorynth::UIProgressBar::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  if (!m_progressValue.HasSource()) {
    m_progressValue.SetValue(m_progress);
  }
  visitor.Field("progress", m_progressValue);
  if (!m_progressValue.HasSource()) {
    SetProgress(m_progressValue.GetValue());
  }
  visitor.Field("background_color", m_backgroundColor);
  visitor.Field("fill_color", m_fillColor);
  visitor.Field("fill_direction", m_fillDirection, FillDirectionNames);
}

void zorynth::UIProgressBar::BindProgress(
    const DataSourceHandle<float> &progress) {
  m_progressValue.Bind(progress);
}

void zorynth::UIProgressBar::BindProgress(DataSource<float> &progress) {
  m_progressValue.Bind(progress);
}

void zorynth::UIProgressBar::OnInitialize(const GameContext &context) {
  if (m_progressValue.HasSource()) {
    m_progressValue.Bind(context.DataSources, context.Assets, this);
  }
}

void zorynth::UIProgressBar::OnUpdate(const GameContext &) {
  if (m_progressValue.ConsumeChange()) {
    m_progress = ClampProgress(m_progressValue.GetValue());
  }
}

void zorynth::UIProgressBar::OnCleanUp(const GameContext &) {
  m_progressValue.Unbind();
}

void zorynth::UIProgressBar::SetProgress(float progress) {
  if (!(progress >= 0.f && progress <= 1.f)) {
    Fatal("UIProgressBar::SetProgress: progress must be between 0 and 1");
  }
  m_progress = progress;
}

sf::FloatRect zorynth::UIProgressBar::GetFillRect() const {
  const sf::FloatRect rect = GetRect();
  const sf::Vector2f horizontalFill{rect.size.x * m_progress, rect.size.y};
  const sf::Vector2f verticalFill{rect.size.x, rect.size.y * m_progress};
  const sf::Vector2f emptySize =
      rect.size - sf::Vector2f(horizontalFill.x, verticalFill.y);
  switch (m_fillDirection) {
  case UIFillDirection::LeftToRight:
    return {rect.position, horizontalFill};
  case UIFillDirection::RightToLeft:
    return {rect.position + sf::Vector2f(emptySize.x, 0.f), horizontalFill};
  case UIFillDirection::BottomToTop:
    return {rect.position + sf::Vector2f(0.f, emptySize.y), verticalFill};
  case UIFillDirection::TopToBottom:
    return {rect.position, verticalFill};
  }
  Fatal("UIProgressBar::GetFillRect: unknown fill direction");
}

void zorynth::UIProgressBar::DrawSelf(sf::RenderTarget &target,
                                      sf::RenderStates states) const {
  DrawRect(target, states, GetRect(), m_backgroundColor);
  DrawRect(target, states, GetFillRect(), m_fillColor);
}
