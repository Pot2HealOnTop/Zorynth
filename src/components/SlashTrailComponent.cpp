#include "components/SlashTrailComponent.h"
#include "components/SlashComponent.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include <cstdint>

namespace {
float Quantize(float value, int levels) {
  int step = static_cast<int>(value * static_cast<float>(levels));
  step = step < 0 ? 0 : step;
  step = step >= levels ? levels - 1 : step;
  return static_cast<float>(step) / static_cast<float>(levels - 1);
}

std::uint8_t Scale(std::uint8_t channel, float factor) {
  return static_cast<std::uint8_t>(static_cast<float>(channel) * factor);
}

sf::Color Lighten(sf::Color color) {
  return {static_cast<std::uint8_t>(color.r + (255 - color.r) / 2),
          static_cast<std::uint8_t>(color.g + (255 - color.g) / 2),
          static_cast<std::uint8_t>(color.b + (255 - color.b) / 2), color.a};
}
} // namespace

zorynth::SlashTrailComponent::SlashTrailComponent(Handle<Entity> owner,
                                                  Handle<Transform> transform,
                                                  Handle<SlashComponent> slash)
    : RenderableComponent(owner, transform), m_slash(slash),
      m_vertices(sf::PrimitiveType::Triangles) {}

void zorynth::SlashTrailComponent::Initialize_impl(const GameContext &) {
  m_fadeElapsed = m_fadeDuration;
}

void zorynth::SlashTrailComponent::Update(const GameContext &context) {
  m_vertices.clear();
  if (!m_slash.IsValid()) {
    return;
  }
  if (m_slash.Get().IsSlashing()) {
    m_fadeElapsed = sf::Time::Zero;
    Rebuild(1.f);
    return;
  }
  if (m_fadeElapsed >= m_fadeDuration) {
    return;
  }
  m_fadeElapsed += context.ElapsedTime;
  if (m_fadeElapsed < m_fadeDuration) {
    Rebuild(1.f - m_fadeElapsed / m_fadeDuration);
  }
}

void zorynth::SlashTrailComponent::CleanUp_impl(const GameContext &) {
  m_vertices.clear();
}

void zorynth::SlashTrailComponent::SetRadii(float inner, float outer) {
  if (inner < 0.f || inner > outer) {
    Fatal("SlashTrailComponent::SetRadii: invalid radii");
  }
  m_innerRadius = inner;
  m_outerRadius = outer;
}

void zorynth::SlashTrailComponent::SetTexelSize(float texelSize) {
  if (texelSize <= 0.f) {
    Fatal("SlashTrailComponent::SetTexelSize: texel size must be positive");
  }
  m_texelSize = texelSize;
}

void zorynth::SlashTrailComponent::SetLength(sf::Angle length) {
  if (length <= sf::Angle::Zero) {
    Fatal("SlashTrailComponent::SetLength: length must be positive");
  }
  m_length = length;
}

void zorynth::SlashTrailComponent::SetFadeDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("SlashTrailComponent::SetFadeDuration: duration must be positive");
  }
  m_fadeDuration = duration;
}

void zorynth::SlashTrailComponent::Rebuild(float fade) {
  const SlashComponent &slash = m_slash.Get();
  const sf::Angle swept = slash.GetSweptArc();
  const sf::Angle tail = swept > m_length ? swept - m_length : sf::Angle::Zero;
  const sf::Angle covered = swept - tail;
  if (covered <= sf::Angle::Zero) {
    return;
  }
  const sf::Angle start = slash.GetStartAngle() + tail;
  const int segments = static_cast<int>(covered / m_segment) + 1;
  int bands = static_cast<int>((m_outerRadius - m_innerRadius) / m_texelSize);
  bands = bands < 1 ? 1 : bands;
  const float bandSize = (m_outerRadius - m_innerRadius) / static_cast<float>(bands);
  const sf::Color edge = Lighten(m_color);

  for (int segment = 0; segment < segments; segment++) {
    const float along =
        (static_cast<float>(segment) + 1.f) / static_cast<float>(segments);
    const float alongAlpha = Quantize(along, AlphaLevels);
    if (alongAlpha <= 0.f) {
      continue;
    }
    const sf::Angle from =
        start + covered * (static_cast<float>(segment) / static_cast<float>(segments));
    const sf::Angle to = start + covered * along;
    for (int band = 0; band < bands; band++) {
      const float across =
          (static_cast<float>(band) + 1.f) / static_cast<float>(bands);
      const float alpha = Quantize(across * across, AlphaLevels) * alongAlpha * fade;
      if (alpha <= 0.f) {
        continue;
      }
      sf::Color color = band == bands - 1 ? edge : m_color;
      color.a = Scale(color.a, alpha);
      const float inner = m_innerRadius + bandSize * static_cast<float>(band);
      AppendQuad(from, to, inner, inner + bandSize, color);
    }
  }
}

void zorynth::SlashTrailComponent::AppendQuad(sf::Angle from, sf::Angle to,
                                              float inner, float outer,
                                              sf::Color color) {
  const sf::Vector2f innerFrom(inner, from);
  const sf::Vector2f outerFrom(outer, from);
  const sf::Vector2f innerTo(inner, to);
  const sf::Vector2f outerTo(outer, to);
  m_vertices.append({innerFrom, color});
  m_vertices.append({outerFrom, color});
  m_vertices.append({outerTo, color});
  m_vertices.append({innerFrom, color});
  m_vertices.append({outerTo, color});
  m_vertices.append({innerTo, color});
}
