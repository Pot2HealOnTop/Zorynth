#include "core/RandomGenerator.h"
#include "core/Fatal.h"

zorynth::RandomGenerator::RandomGenerator()
    : m_engine(std::random_device{}()) {}

int zorynth::RandomGenerator::NextInt(int minimum, int maximum) {
  if (minimum > maximum) {
    Fatal("RandomGenerator::NextInt: minimum greater than maximum");
  }
  std::uniform_int_distribution<int> distribution(minimum, maximum);
  return distribution(m_engine);
}

float zorynth::RandomGenerator::NextFloat(float minimum, float maximum) {
  if (minimum > maximum) {
    Fatal("RandomGenerator::NextFloat: minimum greater than maximum");
  }
  std::uniform_real_distribution<float> distribution(minimum, maximum);
  return distribution(m_engine);
}
