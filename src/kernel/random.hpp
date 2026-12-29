#pragma once

#include <stdint.h>

namespace kernel {

  void seedRandom(uint32_t seed) noexcept;
  uint32_t nextRandom() noexcept;
  int32_t randomRange(int32_t minValue, int32_t maxValue) noexcept;

}  // namespace kernel
