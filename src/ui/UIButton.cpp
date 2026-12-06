#include "ui/UIButton.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/ZObject.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElementType.h"

namespace {
const zorynth::UIElementRegistration<zorynth::UIButton>
    Registration("UIButton");

zorynth::IUIButtonListener *AsListener(zorynth::ZObject &object) {
  return dynamic_cast<zorynth::IUIButtonListener *>(&object);
}
} // namespace

zorynth::UIButton::UIButton() {
  SetFocusable(true);
  RefreshBackgroundColor();
}

void zorynth::UIButton::Describe(FieldVisitor &visitor) {
  UIPanel::Describe(visitor);
  visitor.Field("normal_color", m_normalColor);
  visitor.Field("focused_color", m_focusedColor);
  visitor.Field("on_press", m_onPress);
  RefreshBackgroundColor();
}

void zorynth::UIButton::OnInitialize(const GameContext &context) {
  UIPanel::OnInitialize(context);
  m_onPress.Bind(context.DataSources, *this);
}

void zorynth::UIButton::OnCleanUp(const GameContext &context) {
  m_onPress.Unbind();
  UIPanel::OnCleanUp(context);
}

void zorynth::UIButton::SetNormalColor(sf::Color color) {
  m_normalColor = color;
  RefreshBackgroundColor();
}

void zorynth::UIButton::SetFocusedColor(sf::Color color) {
  m_focusedColor = color;
  RefreshBackgroundColor();
}

void zorynth::UIButton::Subscribe(Handle<ZObject> listener) {
  if (!listener.IsValid()) {
    Fatal("UIButton::Subscribe: invalid listener");
  }
  if (AsListener(listener.Get()) == nullptr) {
    Fatal("UIButton::Subscribe: listener does not implement "
          "IUIButtonListener");
  }
  if (IsSubscribed(listener)) {
    Fatal("UIButton::Subscribe: listener already subscribed");
  }
  if (m_listenerCount >= MaxListeners) {
    Fatal("UIButton::Subscribe: listener capacity exceeded");
  }
  m_listeners[m_listenerCount] = listener;
  m_listenerCount++;
}

void zorynth::UIButton::Unsubscribe(Handle<ZObject> listener) {
  for (std::size_t index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      for (std::size_t next = index + 1; next < m_listenerCount; next++) {
        m_listeners[next - 1] = m_listeners[next];
      }
      m_listenerCount--;
      m_listeners[m_listenerCount].Reset();
      return;
    }
  }
  Fatal("UIButton::Unsubscribe: listener not subscribed");
}

void zorynth::UIButton::Press() {
  Handle<ZObject> listenersToNotify[MaxListeners]{};
  const std::size_t listenersToNotifyCount = m_listenerCount;
  for (std::size_t index = 0; index < listenersToNotifyCount; index++) {
    listenersToNotify[index] = m_listeners[index];
  }
  for (std::size_t index = 0; index < listenersToNotifyCount; index++) {
    if (listenersToNotify[index].IsValid()) {
      AsListener(listenersToNotify[index].Get())->OnButtonPressed(*this);
    }
  }
  if (m_onPress.IsBound()) {
    m_onPress.Execute();
  }
}

void zorynth::UIButton::RefreshBackgroundColor() {
  SetBackgroundColor(IsFocused() ? m_focusedColor : m_normalColor);
}

bool zorynth::UIButton::IsSubscribed(Handle<ZObject> listener) const {
  for (std::size_t index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      return true;
    }
  }
  return false;
}
