#include "arch/x86_64/pit.hpp"
#include "arch/x86_64/cpu.hpp"
#include "arch/x86_64/idt.hpp"
#include "arch/x86_64/pic.hpp"
#include "arch/x86_64/port.hpp"

namespace {

  constexpr uint16_t PIT_CHANNEL_0_DATA_PORT = 0x40;
  constexpr uint16_t PIT_COMMAND_PORT = 0x43;

  // Base oscillator frequency of the Intel 8253/8254 PIT chip (1.193182 MHz)
  constexpr uint32_t PIT_BASE_FREQUENCY_HZ = 1193182;

  // Command byte: Channel 0 (bits 7..6 = 00), Access mode lobyte/hibyte (bits 5..4 = 11),
  // Mode 2 Rate Generator (bits 3..1 = 010), Binary mode (bit 0 = 0)
  constexpr uint8_t PIT_COMMAND_CHANNEL0_RATE_GENERATOR = 0x34;

}  // namespace

namespace arch {

  void ProgrammableIntervalTimer::initialize(uint32_t frequencyHz) noexcept {
    if (frequencyHz == 0) {
      frequencyHz = DEFAULT_FREQUENCY_HZ;
    }

    uint32_t divisor = PIT_BASE_FREQUENCY_HZ / frequencyHz;
    if (divisor == 0) {
      divisor = 1;
    } else if (divisor > 0xFFFF) {
      divisor = 0xFFFF;
    }

    mFrequencyHz = PIT_BASE_FREQUENCY_HZ / divisor;
    mTicks = 0;

    InterruptDescriptorTable::registerHandler(  //
        pic::toInterruptVector(pic::InterruptRequest::Timer),
        [](InterruptFrame&) noexcept {
          mTicks = mTicks + 1;
          pic::sendEndOfInterrupt(pic::InterruptRequest::Timer);
        }  //
    );

    port::write<uint8_t>(PIT_COMMAND_PORT, PIT_COMMAND_CHANNEL0_RATE_GENERATOR);
    port::write<uint8_t>(PIT_CHANNEL_0_DATA_PORT, static_cast<uint8_t>(divisor & 0xFF));
    port::write<uint8_t>(PIT_CHANNEL_0_DATA_PORT, static_cast<uint8_t>((divisor >> 8) & 0xFF));

    pic::unmask(pic::InterruptRequest::Timer);
  }

  uint64_t ProgrammableIntervalTimer::ticks() noexcept {
    return mTicks;
  }

  uint64_t ProgrammableIntervalTimer::uptimeMilliseconds() noexcept {
    return (mTicks * 1000) / mFrequencyHz;
  }

  void ProgrammableIntervalTimer::sleepMilliseconds(uint64_t milliseconds) noexcept {
    const uint64_t targetTicks = mTicks + ((milliseconds * mFrequencyHz) + 999) / 1000;
    while (mTicks < targetTicks) {
      cpu::waitForInterrupt();
    }
  }

}  // namespace arch
