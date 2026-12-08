#include "ui/UIContextMenu.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"
#include "core/ZObject.h"
#include "ui/IUIContextMenuListener.h"
#include "ui/UIButton.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"

namespace {
REGISTER_UI_ELEMENT(UIContextMenu);
} // namespace

zorynth::UIContextMenu::UIContextMenu() {
  SetBackgroundColor(DefaultBackgroundColor);
  SetVisible(false);
}

zorynth::Handle<zorynth::UIContextMenu>
zorynth::UIContextMenu::FindFrom(UIElement &element) {
  UIElement *ancestor = &element;
  while (ancestor->GetParent().IsValid()) {
    ancestor = &ancestor->GetParent().Get();
    const Handle<UIContextMenu> found =
        ancestor->FindChild<UIContextMenu>(ElementName);
    if (found.IsValid()) {
      return found;
    }
  }
  return {};
}

void zorynth::UIContextMenu::Describe(FieldVisitor &visitor) {
  UIPanel::Describe(visitor);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UIContextMenu::Describe: character size must be positive");
  }
  m_characterSize = static_cast<unsigned>(characterSize);
  visitor.Field("row_height", m_rowHeight);
  if (m_rowHeight <= 0.f) {
    Fatal("UIContextMenu::Describe: row height must be positive");
  }
  visitor.Field("width", m_width);
  if (m_width <= 0.f) {
    Fatal("UIContextMenu::Describe: width must be positive");
  }
}

void zorynth::UIContextMenu::Open(sf::Vector2f point,
                                  Handle<ZObject> listener) {
  if (!listener.IsValid() ||
      dynamic_cast<IUIContextMenuListener *>(&listener.Get()) == nullptr) {
    Fatal("UIContextMenu::Open: the listener must be a context menu listener");
  }
  Close();
  m_listener = listener;
  m_point = point;
}

void zorynth::UIContextMenu::AddAction(std::string_view label) {
  if (!IsOpen()) {
    Fatal("UIContextMenu::AddAction: menu is not open");
  }
  if (m_actionCount >= MaxActions) {
    Fatal("UIContextMenu::AddAction: too many actions");
  }
  const Handle<UIButton> button = AddChild<UIButton>();
  button.Get().SetPosition(
      {0.f, m_rowHeight * static_cast<float>(m_actionCount)});
  button.Get().SetAnchors({0.f, 0.f}, {1.f, 0.f});
  button.Get().SetSize({0.f, m_rowHeight});
  button.Get().Subscribe(HandleOf<ZObject>(*this));
  const Handle<UIText> text = button.Get().AddChild<UIText>();
  text.Get().SetFont(m_font);
  text.Get().SetCharacterSize(m_characterSize);
  text.Get().SetAlignment({0.f, 0.5f});
  text.Get().SetPosition({LabelMargin, 0.f});
  text.Get().SetString(label);
  m_actions[m_actionCount] = button;
  m_actionCount++;
  PlaceInParent();
  SetVisible(true);
}

void zorynth::UIContextMenu::Close() {
  for (int index = 0; index < m_actionCount; index++) {
    RemoveChild(m_actions[index].Cast<UIElement>());
    m_actions[index].Reset();
  }
  m_actionCount = 0;
  m_listener.Reset();
  m_isClosingOnNextUpdate = false;
  SetVisible(false);
}

void zorynth::UIContextMenu::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_actionCount; index++) {
    if (&m_actions[index].Get() != &button) {
      continue;
    }
    const Handle<ZObject> listener = m_listener;
    Close();
    if (listener.IsValid()) {
      dynamic_cast<IUIContextMenuListener &>(listener.Get())
          .OnContextAction(index);
    }
    return;
  }
}

void zorynth::UIContextMenu::OnUpdate(const GameContext &context) {
  UIPanel::OnUpdate(context);
  if (m_isClosingOnNextUpdate || (IsOpen() && !m_listener.IsValid())) {
    Close();
  }
  const action::UI &actions = context.Input.GetUIActionMap();
  m_isClosingOnNextUpdate =
      IsOpen() && (actions.Click.IsPressedThisFrame() ||
                   actions.ContextClick.IsPressedThisFrame() ||
                   actions.Cancel.IsPressedThisFrame());
}

void zorynth::UIContextMenu::PlaceInParent() {
  sf::FloatRect bounds;
  if (GetParent().IsValid()) {
    bounds = GetParent().Get().GetRect();
  }
  const sf::Vector2f size(m_width,
                          m_rowHeight * static_cast<float>(m_actionCount));
  sf::Vector2f position = m_point - bounds.position;
  if (position.x + size.x > bounds.size.x) {
    position.x = bounds.size.x - size.x;
  }
  if (position.y + size.y > bounds.size.y) {
    position.y = bounds.size.y - size.y;
  }
  SetAnchors({0.f, 0.f}, {0.f, 0.f});
  SetPivot({0.f, 0.f});
  SetPosition(position);
  SetSize(size);
}
