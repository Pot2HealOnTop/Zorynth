#ifndef __DESTROY_AFTER_DELAY_COMPONENT
#define __DESTROY_AFTER_DELAY_COMPONENT

#include "core/Component.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class DestroyAfterDelayComponent : public Component {
public:
  explicit DestroyAfterDelayComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetDelay(sf::Time delay);
  sf::Time GetDelay() const { return m_delay; }
  sf::Time GetElapsed() const { return m_elapsed; }

private:
  sf::Time m_delay = sf::seconds(1.f);
  sf::Time m_elapsed = sf::Time::Zero;
};
} // namespace zorynth

#endif // __DESTROY_AFTER_DELAY_COMPONENT
