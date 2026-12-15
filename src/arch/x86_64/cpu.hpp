#pragma once

#include "arch/x86_64/port.hpp"
#include "arch/x86_64/idt.hpp"

namespace arch::cpu {

  inline void disableInterrupts() noexcept {
    asm volatile("cli" ::: "memory");
  }

  inline void enableInterrupts() noexcept {
    asm volatile("sti" ::: "memory");
  }

  inline void waitForInterrupt() noexcept {
    asm volatile("hlt");
  }

  inline void pause() noexcept {
    asm volatile("pause");
  }

  [[noreturn]] inline void halt() noexcept {
    disableInterrupts();
    while (true) {
      waitForInterrupt();
    }
  }

  [[noreturn]] inline void reboot() noexcept {
    constexpr uint16_t PS2_COMMAND_PORT = 0x64;
    constexpr uint8_t PS2_INPUT_BUFFER_FULL = 0x02;
    constexpr uint8_t PS2_CMD_PULSE_RESET = 0xFE;
    constexpr size_t PS2_POLL_MAX_ATTEMPTS = 100000;

    constexpr uint16_t PCI_RESET_CONTROL_PORT = 0xCF9;
    constexpr uint8_t PCI_SYSTEM_AND_CPU_RESET = 0x06;

    disableInterrupts();

    // Pulse the CPU reset line via the 8042 PS/2 keyboard controller (port 0x64, command 0xFE)
    for (size_t i = 0; i < PS2_POLL_MAX_ATTEMPTS; ++i) {
      if ((port::read<uint8_t>(PS2_COMMAND_PORT) & PS2_INPUT_BUFFER_FULL) == 0) {
        break;
      }
      pause();
    }
    port::write<uint8_t>(PS2_COMMAND_PORT, PS2_CMD_PULSE_RESET);

    // Fallback 1: PCI/chipset reset control register (port 0xCF9)
    port::write<uint8_t>(PCI_RESET_CONTROL_PORT, PCI_SYSTEM_AND_CPU_RESET);

    // Fallback 2: load a null IDT and trigger an interrupt to force a triple-fault reset
    InterruptDescriptorTable::invalidate();
    asm volatile("int3");

    halt();
  }

}  // namespace arch::cpu
