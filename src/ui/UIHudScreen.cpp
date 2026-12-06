#include "ui/UIHudScreen.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "data/PlayerDataSourceKeys.h"
#include "ui/UIProgressBar.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

namespace {
constexpr sf::Vector2f BottomRight{1.f, 1.f};
constexpr float ScreenMargin = 16.f;
constexpr sf::Vector2f HealthBarSize{200.f, 16.f};
constexpr sf::Color HealthBarBackgroundColor{40, 20, 20, 200};
constexpr sf::Color HealthBarFillColor{200, 50, 50};
} // namespace

void zorynth::UIHudScreen::OnInitialize(const GameContext &context) {
  m_healthBar = AddChild<UIProgressBar>();
  UIProgressBar &healthBar = m_healthBar.Get();
  healthBar.SetAnchors(BottomRight, BottomRight);
  healthBar.SetPivot(BottomRight);
  healthBar.SetPosition({-ScreenMargin, -ScreenMargin});
  healthBar.SetSize(HealthBarSize);
  healthBar.SetBackgroundColor(HealthBarBackgroundColor);
  healthBar.SetFillColor(HealthBarFillColor);
  healthBar.BindProgress(context.DataSources.Acquire(PlayerHealthRatio));
}
