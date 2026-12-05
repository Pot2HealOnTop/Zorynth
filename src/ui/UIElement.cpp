#include "ui/UIElement.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>

namespace {
const zorynth::UIElementRegistration<zorynth::UIElement>
    Registration("UIElement");
} // namespace

void zorynth::UIElement::Initialize(const GameContext &context) {
  if (m_isInitialized) {
    return;
  }
  m_isInitialized = true;
  OnInitialize(context);
  for (std::size_t index = 0; index < m_childCount; index++) {
    m_children[index]->Initialize(context);
  }
}

void zorynth::UIElement::Update(const GameContext &context) {
  FlushRemove(context);
  OnUpdate(context);
  for (std::size_t index = 0; index < m_childCount; index++) {
    UIElement &child = m_children[index].Get();
    child.Initialize(context);
    child.Update(context);
  }
}

void zorynth::UIElement::CleanUp(const GameContext &context) {
  if (!m_isInitialized) {
    return;
  }
  for (std::size_t index = m_childCount; index > 0; index--) {
    m_children[index - 1]->CleanUp(context);
  }
  OnCleanUp(context);
  m_isInitialized = false;
}

void zorynth::UIElement::Describe(FieldVisitor &visitor) {
  visitor.Field("visible", m_isVisible);
}

void zorynth::UIElement::RemoveChild(Handle<UIElement> child) {
  if (FindChildIndex(child) >= m_childCount) {
    Fatal("UIElement::RemoveChild: element is not a child");
  }
  if (IsPendingRemove(child)) {
    return;
  }
  m_pendingRemove[m_pendingRemoveCount] = child;
  m_pendingRemoveCount++;
}

void zorynth::UIElement::Destroy() {
  if (!m_parent.IsValid()) {
    Fatal("UIElement::Destroy: an element without parent cannot be "
          "destroyed");
  }
  m_parent.Get().RemoveChild(HandleOf<UIElement>(*this));
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIElement::GetChild(std::size_t index) {
  if (index >= m_childCount) {
    Fatal("UIElement::GetChild: index out of range");
  }
  return m_children[index].GetHandle();
}

zorynth::Handle<const zorynth::UIElement>
zorynth::UIElement::GetChild(std::size_t index) const {
  if (index >= m_childCount) {
    Fatal("UIElement::GetChild: index out of range");
  }
  return m_children[index].GetHandle();
}

void zorynth::UIElement::draw(sf::RenderTarget &target,
                              sf::RenderStates states) const {
  if (!m_isVisible) {
    return;
  }
  DrawSelf(target, states);
  for (std::size_t index = 0; index < m_childCount; index++) {
    target.draw(m_children[index].Get(), states);
  }
}

void zorynth::UIElement::FlushRemove(const GameContext &context) {
  for (std::size_t pending = 0; pending < m_pendingRemoveCount; pending++) {
    const std::size_t index = FindChildIndex(m_pendingRemove[pending]);
    m_pendingRemove[pending].Reset();
    m_children[index]->CleanUp(context);
    m_children[index].Reset();
    for (std::size_t next = index + 1; next < m_childCount; next++) {
      m_children[next - 1] = std::move(m_children[next]);
    }
    m_childCount--;
  }
  m_pendingRemoveCount = 0;
}

std::size_t
zorynth::UIElement::FindChildIndex(Handle<const UIElement> child) const {
  for (std::size_t index = 0; index < m_childCount; index++) {
    if (m_children[index].GetHandle() == child) {
      return index;
    }
  }
  return m_childCount;
}

bool zorynth::UIElement::IsPendingRemove(Handle<const UIElement> child) const {
  for (std::size_t index = 0; index < m_pendingRemoveCount; index++) {
    if (m_pendingRemove[index] == child) {
      return true;
    }
  }
  return false;
}
