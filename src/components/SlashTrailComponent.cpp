#include "components/SlashTrailComponent.h"
#include "components/SlashComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include <cstdint>

namespace {
sf::Color Lighten(sf::Color color) {
  return {static_cast<std::uint8_t>(color.r + (255 - color.r) / 2),
          static_cast<std::uint8_t>(color.g + (255 - color.g) / 2),
          static_cast<std::uint8_t>(color.b + (255 - color.b) / 2), color.a};
}

const zorynth::ComponentRegistration<zorynth::SlashTrailComponent>
    Registration("SlashTrailComponent");
} // namespace

zorynth::SlashTrailComponent::SlashTrailComponent(Handle<Entity> owner)
    : RenderableComponent(owner), m_vertices(sf::PrimitiveType::Triangles) {}

void zorynth::SlashTrailComponent::SetSlash(Handle<SlashComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("SlashTrailComponent::SetSlash: slash owned by another entity");
  }
  m_slash = slash;
}

void zorynth::SlashTrailComponent::Initialize_impl(const GameContext &) {
  m_retractElapsed = m_retractDuration;
}

void zorynth::SlashTrailComponent::Update(const GameContext &context) {
  m_vertices.clear();
  if (!m_slash.IsValid()) {
    return;
  }
  if (m_slash.Get().IsSlashing()) {
    m_retractElapsed = sf::Time::Zero;
    Rebuild(0.f);
    return;
  }
  if (m_retractElapsed >= m_retractDuration) {
    return;
  }
  m_retractElapsed += context.ElapsedTime;
  if (m_retractElapsed < m_retractDuration) {
    Rebuild(m_retractElapsed / m_retractDuration);
  }
}

void zorynth::SlashTrailComponent::CleanUp_impl(const GameContext &) {
  m_vertices.clear();
}

void zorynth::SlashTrailComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  Handle<SlashComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
  visitor.Field("centered_on_parent", m_isCenteredOnParent);
  sf::Color color = m_color;
  visitor.Field("color", color);
  SetColor(color);
  float innerRadius = m_innerRadius;
  float outerRadius = m_outerRadius;
  visitor.Field("inner_radius", innerRadius);
  visitor.Field("outer_radius", outerRadius);
  SetRadii(innerRadius, outerRadius);
  float texelSize = m_texelSize;
  visitor.Field("texel_size", texelSize);
  SetTexelSize(texelSize);
  sf::Angle length = m_length;
  visitor.Field("length", length);
  SetLength(length);
  sf::Time retractDuration = m_retractDuration;
  visitor.Field("retract_duration", retractDuration);
  SetRetractDuration(retractDuration);
}

zorynth::Handle<const zorynth::Transform>
zorynth::SlashTrailComponent::GetDrawTransform() const {
  const Handle<const Transform> transform = GetTransform();
  if (m_isCenteredOnParent && transform.IsValid()) {
    return transform.Get().GetParent();
  }
  return transform;
}

void zorynth::SlashTrailComponent::SetColor(sf::Color color) {
  m_color = color;
  m_edgeColor = Lighten(color);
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

void zorynth::SlashTrailComponent::SetRetractDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("SlashTrailComponent::SetRetractDuration: duration must be positive");
  }
  m_retractDuration = duration;
}

void zorynth::SlashTrailComponent::Rebuild(float retract) {
  const SlashComponent &slash = m_slash.Get();
  const sf::Angle swept = slash.GetSweptArc();
  sf::Angle tail = swept > m_length ? swept - m_length : sf::Angle::Zero;
  tail += (swept - tail) * retract;
  const sf::Angle covered = swept - tail;
  if (covered <= sf::Angle::Zero) {
    return;
  }
  const sf::Angle start = slash.GetStartAngle() + tail;
  const int extent = static_cast<int>(m_outerRadius / m_texelSize) + 1;

  for (int y = -extent; y < extent; y++) {
    int runStart = -extent;
    Cell runCell = Cell::Empty;
    for (int x = -extent; x <= extent; x++) {
      const sf::Vector2f center{(static_cast<float>(x) + 0.5f) * m_texelSize,
                                (static_cast<float>(y) + 0.5f) * m_texelSize};
      const Cell cell =
          x == extent ? Cell::Empty : Classify(center, start, covered);
      if (cell == runCell) {
        continue;
      }
      if (runCell != Cell::Empty) {
        AppendRun(runStart, x, y, runCell);
      }
      runStart = x;
      runCell = cell;
    }
  }
}

zorynth::SlashTrailComponent::Cell
zorynth::SlashTrailComponent::Classify(sf::Vector2f point, sf::Angle start,
                                       sf::Angle covered) const {
  const float radius = point.length();
  if (radius > m_outerRadius || radius < m_innerRadius) {
    return Cell::Empty;
  }
  const sf::Angle offset = (point.angle() - start).wrapUnsigned();
  if (offset > covered) {
    return Cell::Empty;
  }
  const float progress = offset / covered;
  const float maxWidth = m_outerRadius - m_innerRadius;
  const float width = m_texelSize + (maxWidth - m_texelSize) * progress;
  if (radius < m_outerRadius - width) {
    return Cell::Empty;
  }
  return radius > m_outerRadius - m_texelSize ? Cell::Edge : Cell::Fill;
}

void zorynth::SlashTrailComponent::AppendRun(int fromX, int toX, int y,
                                             Cell cell) {
  const sf::Color color = cell == Cell::Edge ? m_edgeColor : m_color;
  const float left = static_cast<float>(fromX) * m_texelSize;
  const float right = static_cast<float>(toX) * m_texelSize;
  const float top = static_cast<float>(y) * m_texelSize;
  const float bottom = top + m_texelSize;
  m_vertices.append({{left, top}, color});
  m_vertices.append({{right, top}, color});
  m_vertices.append({{right, bottom}, color});
  m_vertices.append({{left, top}, color});
  m_vertices.append({{right, bottom}, color});
  m_vertices.append({{left, bottom}, color});
}
