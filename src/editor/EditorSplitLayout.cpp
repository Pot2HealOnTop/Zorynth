#include "editor/EditorSplitLayout.h"
#include "core/Fatal.h"
#include "ui/UIElement.h"
#include "ui/UISplitter.h"

namespace {
float GetOffset(const zorynth::Handle<zorynth::UISplitter> &splitter) {
  return splitter.IsValid() ? splitter.Get().GetOffset() : 0.f;
}
} // namespace

void zorynth::EditorSplitLayout::SetSplitters(Handle<UISplitter> sidebar,
                                              Handle<UISplitter> right,
                                              Handle<UISplitter> list) {
  m_sidebar = sidebar;
  m_right = right;
  m_list = list;
}

void zorynth::EditorSplitLayout::AddPart(Handle<UIElement> element, Role role) {
  if (!element.IsValid()) {
    Fatal("EditorSplitLayout::AddPart: invalid element");
  }
  if (m_partCount >= MaxParts) {
    Fatal("EditorSplitLayout::AddPart: too many parts");
  }
  Part &part = m_parts[m_partCount];
  part.Element = element;
  part.PartRole = role;
  part.BasePosition = element.Get().GetPosition();
  part.BaseSize = element.Get().GetSize();
  m_partCount++;
}

void zorynth::EditorSplitLayout::Apply(float width, float minCenterWidth) {
  float sidebar = GetOffset(m_sidebar);
  float right = GetOffset(m_right);
  KeepCenterWidth(width, minCenterWidth, sidebar, right);
  const float list = GetOffset(m_list);
  for (int index = 0; index < m_partCount; index++) {
    ResizePart(m_parts[index], sidebar, right, list);
  }
}

void zorynth::EditorSplitLayout::KeepCenterWidth(float width,
                                                 float minCenterWidth,
                                                 float &sidebar,
                                                 float &right) const {
  const int center = FindCenterPart();
  if (width <= 0.f || center < 0 || !m_sidebar.IsValid() ||
      !m_right.IsValid()) {
    return;
  }
  const float baseWidth = width + m_parts[center].BaseSize.x;
  const float missing = minCenterWidth - (baseWidth + right - sidebar);
  if (missing <= 0.f) {
    return;
  }
  const float minSidebar = m_sidebar.Get().GetMinOffset();
  const float sidebarShrink =
      sidebar - missing < minSidebar ? sidebar - minSidebar : missing;
  sidebar -= sidebarShrink;
  right += missing - sidebarShrink;
}

void zorynth::EditorSplitLayout::ResizePart(const Part &part, float sidebar,
                                            float right, float list) const {
  sf::Vector2f positionDelta;
  sf::Vector2f sizeDelta;
  switch (part.PartRole) {
  case Role::Sidebar:
    sizeDelta = {sidebar, 0.f};
    break;
  case Role::BesideSidebar:
    positionDelta = {sidebar, 0.f};
    sizeDelta = {-sidebar, 0.f};
    break;
  case Role::Center:
    positionDelta = {sidebar, 0.f};
    sizeDelta = {right - sidebar, 0.f};
    break;
  case Role::Right:
    sizeDelta = {-right, 0.f};
    break;
  case Role::List:
    sizeDelta = {0.f, list};
    break;
  case Role::BelowList:
    positionDelta = {0.f, list};
    sizeDelta = {0.f, -list};
    break;
  }
  UIElement &element = part.Element.Get();
  element.SetPosition(part.BasePosition + positionDelta);
  element.SetSize(part.BaseSize + sizeDelta);
}

int zorynth::EditorSplitLayout::FindCenterPart() const {
  for (int index = 0; index < m_partCount; index++) {
    if (m_parts[index].PartRole == Role::Center) {
      return index;
    }
  }
  return -1;
}
