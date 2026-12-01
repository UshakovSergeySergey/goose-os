#pragma once

#include <stdint.h>

namespace arch {

  // Intel 8253/8254 Programmable Interval Timer (PIT) driver.
  // Driven by a fixed 1,193,182 Hz hardware oscillator (14.31818 MHz NTSC crystal / 12).
  // Generates periodic IRQ 0 ticks using a 16-bit integer frequency divisor:
  // at 1000 Hz (divisor = 1193), the actual frequency is ~1000.15 Hz (~0.015% drift,
  // or ~13 seconds per day), which is ample for kernel scheduling and delays.
  class ProgrammableIntervalTimer {
   public:
    static constexpr uint32_t DEFAULT_FREQUENCY_HZ = 1000;  // 1 tick = 1 ms

    static void initialize(uint32_t frequencyHz = DEFAULT_FREQUENCY_HZ) noexcept;

    [[nodiscard]] static uint64_t ticks() noexcept;
    [[nodiscard]] static uint64_t uptimeMilliseconds() noexcept;
    static void sleepMilliseconds(uint64_t milliseconds) noexcept;

   private:
    static inline volatile uint64_t mTicks = 0;
    static inline uint32_t mFrequencyHz = DEFAULT_FREQUENCY_HZ;
  };

}  // namespace arch
