#include "core/RenderManager.h"
#include "components/RenderableComponent.h"
#include "core/Fatal.h"
#include <SFML/Graphics/RenderTarget.hpp>

void zorynth::RenderManager::Register(Handle<RenderableComponent> renderable) {
  if (!renderable.IsValid()) {
    Fatal("RenderManager::Register: invalid renderable");
  }
  if (m_count >= MaxRenderables) {
    Fatal("RenderManager::Register: renderable capacity exceeded");
  }
  for (std::size_t index = 0; index < m_count; index++) {
    if (m_renderables[index] == renderable) {
      Fatal("RenderManager::Register: renderable already registered");
    }
  }

  RenderableComponent &component = renderable.Get();
  component.m_isZOrderDirty = false;

  std::size_t position = m_count;
  while (position > 0 && m_renderables[position - 1].IsValid() &&
         m_renderables[position - 1].Get().GetZOrder() >
             component.GetZOrder()) {
    m_renderables[position] = m_renderables[position - 1];
    position--;
  }
  m_renderables[position] = renderable;
  m_count++;
}

void zorynth::RenderManager::Unregister(
    Handle<const RenderableComponent> renderable) {
  for (std::size_t index = 0; index < m_count; index++) {
    if (m_renderables[index] == renderable) {
      RemoveAt(index);
      return;
    }
  }
  Fatal("RenderManager::Unregister: renderable not registered");
}

void zorynth::RenderManager::Render(sf::RenderTarget &target) {
  if (Refresh()) {
    Sort();
  }
  for (std::size_t index = 0; index < m_count; index++) {
    target.draw(m_renderables[index].Get());
  }
}

void zorynth::RenderManager::RemoveAt(std::size_t index) {
  for (std::size_t next = index + 1; next < m_count; next++) {
    m_renderables[next - 1] = m_renderables[next];
  }
  m_count--;
  m_renderables[m_count].Reset();
}

bool zorynth::RenderManager::Refresh() {
  bool isDirty = false;
  std::size_t index = 0;
  while (index < m_count) {
    if (!m_renderables[index].IsValid()) {
      RemoveAt(index);
      continue;
    }
    RenderableComponent &renderable = m_renderables[index].Get();
    isDirty = isDirty || renderable.m_isZOrderDirty;
    renderable.m_isZOrderDirty = false;
    index++;
  }
  return isDirty;
}

void zorynth::RenderManager::Sort() {
  for (std::size_t index = 1; index < m_count; index++) {
    const Handle<RenderableComponent> current = m_renderables[index];
    const int zOrder = current.Get().GetZOrder();
    std::size_t position = index;
    while (position > 0 &&
           m_renderables[position - 1].Get().GetZOrder() > zOrder) {
      m_renderables[position] = m_renderables[position - 1];
      position--;
    }
    m_renderables[position] = current;
  }
}
