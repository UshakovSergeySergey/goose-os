#include "kernel/random.hpp"

namespace {

  constexpr uint32_t DEFAULT_SEED = 0x20271231u;
  uint32_t sRngState = DEFAULT_SEED;

}  // namespace

namespace kernel {

  void seedRandom(uint32_t seed) noexcept {
    sRngState = (seed != 0) ? seed : DEFAULT_SEED;
  }

  uint32_t nextRandom() noexcept {
    sRngState ^= sRngState << 13;
    sRngState ^= sRngState >> 17;
    sRngState ^= sRngState << 5;
    return sRngState;
  }

  int32_t randomRange(int32_t minValue, int32_t maxValue) noexcept {
    if (maxValue <= minValue) {
      return minValue;
    }

    const uint32_t span = static_cast<uint32_t>(static_cast<int64_t>(maxValue) - static_cast<int64_t>(minValue) + 1);
    return minValue + static_cast<int32_t>(nextRandom() % span);
  }

}  // namespace kernel
