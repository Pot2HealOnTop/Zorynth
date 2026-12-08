#ifndef __EDITOR_SPLIT_LAYOUT
#define __EDITOR_SPLIT_LAYOUT

#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class UIElement;
class UISplitter;

class EditorSplitLayout {
public:
  static constexpr int MaxParts = 16;
  static constexpr float DefaultMinCenterWidth = 160.f;

  enum class Role { Sidebar, BesideSidebar, Center, Right, List, BelowList };

  void SetSplitters(Handle<UISplitter> sidebar, Handle<UISplitter> right,
                    Handle<UISplitter> list);
  void AddPart(Handle<UIElement> element, Role role);
  void Apply(float width, float minCenterWidth);

private:
  struct Part {
    Handle<UIElement> Element;
    Role PartRole = Role::Sidebar;
    sf::Vector2f BasePosition;
    sf::Vector2f BaseSize;
  };

  void KeepCenterWidth(float width, float minCenterWidth, float &sidebar,
                       float &right) const;
  void ResizePart(const Part &part, float sidebar, float right,
                  float list) const;
  int FindCenterPart() const;

  Handle<UISplitter> m_sidebar;
  Handle<UISplitter> m_right;
  Handle<UISplitter> m_list;
  Part m_parts[MaxParts]{};
  int m_partCount = 0;
};
} // namespace zorynth

#endif // __EDITOR_SPLIT_LAYOUT
