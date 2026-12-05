#ifndef __ACTION
#define __ACTION

#include "input/ActionMap.h"
#include "input/Input.h"
#include <SFML/System/Vector2.hpp>
#include <cassert>
#include <memory>

namespace zorynth::action {
template <typename T> class Action;

template <> class Action<bool> {
public:
  static constexpr std::size_t MaxInput = 32;

  bool WorkUnfocused = false;
  bool BlockableByUI = false;

  void Bind(std::unique_ptr<Input> input) {
    assert(m_count < MaxInput && "reach max input array size");
    m_inputs[m_count++] = std::move(input);
  }

  void Update(bool focused, bool enabled, const ActionMap *blockingMap) {
    const bool active = enabled && (focused || WorkUnfocused);
    m_previous = m_value;
    m_value = false;
    for (std::size_t index = 0; index < m_count; index++) {
      m_inputs[index]->Update();
      const bool isConsumed = IsConsumedBy(*m_inputs[index], blockingMap);
      m_value =
          m_value || (active && !isConsumed && m_inputs[index]->IsPressed());
    }
  }

  bool IsBoundTo(const Input &input) const {
    for (std::size_t index = 0; index < m_count; index++) {
      if (m_inputs[index]->IsSameAs(input)) {
        return true;
      }
    }
    return false;
  }

  bool GetValue() const { return m_value; }
  bool IsPressedThisFrame() const { return m_value && !m_previous; }
  bool IsReleasedThisFrame() const { return !m_value && m_previous; }

private:
  bool IsConsumedBy(const Input &input, const ActionMap *blockingMap) const {
    return BlockableByUI && blockingMap != nullptr &&
           blockingMap->IsEnabled() && blockingMap->IsBoundTo(input);
  }

  std::unique_ptr<Input> m_inputs[MaxInput];
  std::size_t m_count = 0;
  bool m_value = false;
  bool m_previous = false;
};

template <> class Action<float> {
public:
  bool WorkUnfocused = false;
  bool BlockableByUI = false;

  void Bind(std::unique_ptr<Input> negative, std::unique_ptr<Input> positive) {
    m_negative.Bind(std::move(negative));
    m_positive.Bind(std::move(positive));
  }

  void Update(bool focused, bool enabled, const ActionMap *blockingMap) {
    m_negative.BlockableByUI = BlockableByUI;
    m_positive.BlockableByUI = BlockableByUI;
    m_negative.Update(focused || WorkUnfocused, enabled, blockingMap);
    m_positive.Update(focused || WorkUnfocused, enabled, blockingMap);
  }

  bool IsBoundTo(const Input &input) const {
    return m_negative.IsBoundTo(input) || m_positive.IsBoundTo(input);
  }

  float GetValue() const {
    return static_cast<float>(m_positive.GetValue()) -
           static_cast<float>(m_negative.GetValue());
  }

private:
  Action<bool> m_negative;
  Action<bool> m_positive;
};

template <> class Action<sf::Vector2f> {
public:
  bool WorkUnfocused = false;
  bool BlockableByUI = false;

  void Bind(std::unique_ptr<Input> up, std::unique_ptr<Input> down,
            std::unique_ptr<Input> left, std::unique_ptr<Input> right) {
    m_horizontal.Bind(std::move(left), std::move(right));
    m_vertical.Bind(std::move(up), std::move(down));
  }

  void Update(bool focused, bool enabled, const ActionMap *blockingMap) {
    m_horizontal.BlockableByUI = BlockableByUI;
    m_vertical.BlockableByUI = BlockableByUI;
    m_horizontal.Update(focused || WorkUnfocused, enabled, blockingMap);
    m_vertical.Update(focused || WorkUnfocused, enabled, blockingMap);
  }

  bool IsBoundTo(const Input &input) const {
    return m_horizontal.IsBoundTo(input) || m_vertical.IsBoundTo(input);
  }

  sf::Vector2f GetValue() const {
    const sf::Vector2f value{m_horizontal.GetValue(), m_vertical.GetValue()};
    return value == sf::Vector2f{} ? value : value.normalized();
  }

private:
  Action<float> m_horizontal;
  Action<float> m_vertical;
};
} // namespace zorynth::action

#endif // __ACTION
