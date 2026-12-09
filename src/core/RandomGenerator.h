#ifndef __RANDOM_GENERATOR
#define __RANDOM_GENERATOR

#include <random>

namespace zorynth {
class RandomGenerator {
public:
  RandomGenerator();

  void Seed(unsigned seed) { m_engine.seed(seed); }
  int NextInt(int minimum, int maximum);
  float NextFloat(float minimum, float maximum);

private:
  std::mt19937 m_engine;
};
} // namespace zorynth

#endif // __RANDOM_GENERATOR
