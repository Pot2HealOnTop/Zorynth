#ifndef __COMPONENT
#define __COMPONENT

namespace zorynth {
struct GameContext;
class Component {
public:
  Component() = default;
  Component(const Component &) = delete;
  Component(Component &&) = delete;
  Component &operator=(const Component &) = delete;
  Component &operator=(Component &&) = delete;
  virtual ~Component() = default;

  virtual void Initialize(const GameContext &context) = 0;
  virtual void Update(const GameContext &context) = 0;
  virtual void CleanUp(const GameContext &context) = 0;

private:
};
} // namespace zorynth

#endif // __COMPONENT
