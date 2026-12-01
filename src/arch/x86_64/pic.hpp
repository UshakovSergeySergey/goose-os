#pragma once

#include <stdint.h>

// Low-level interface for the dual Intel 8259 Programmable Interrupt Controller (PIC).
// Aggregates hardware interrupt lines (IRQ 0..15) from external devices (timer, keyboard, disks, etc.)
// and routes them to the CPU. On initialization, remaps IRQs to IDT vectors 32..47 so they do not
// collide with x86_64 CPU exceptions (0..31), and provides line masking and End-of-Interrupt (EOI) signaling.
namespace arch::pic {

  // Hardware IRQs 0..15 are remapped to IDT vectors 32..47 (0x20 - 0x2F)
  // to avoid colliding with CPU exceptions (vectors 0..31).
  inline constexpr uint8_t INTERRUPT_VECTOR_OFFSET = 32;

  enum class InterruptRequest : uint8_t {
    Timer = 0,          // System programmable interval timer (PIT)
    Keyboard = 1,       // PS/2 keyboard controller
    Cascade = 2,        // Internal cascade line linking Slave PIC (IRQs 8..15) to Master PIC
    Com2 = 3,           // Serial port COM2 (and COM4)
    Com1 = 4,           // Serial port COM1 (and COM3)
    Lpt2 = 5,           // Parallel port LPT2 (or legacy sound card)
    Floppy = 6,         // Floppy disk controller
    Lpt1 = 7,           // Parallel port LPT1 (also used for Master PIC spurious IRQs)
    Rtc = 8,            // CMOS real-time clock
    Free9 = 9,          // Available for peripherals (ACPI / legacy IRQ 2 redirect)
    Free10 = 10,        // Available for peripherals (PCI / USB / network)
    Free11 = 11,        // Available for peripherals (PCI / USB / sound)
    Mouse = 12,         // PS/2 mouse controller
    Fpu = 13,           // Floating-point unit / math coprocessor error
    PrimaryAta = 14,    // Primary IDE / ATA hard drive channel
    SecondaryAta = 15,  // Secondary IDE / ATA hard drive channel (also Slave PIC spurious IRQs)
  };

  constexpr uint8_t toInterruptVector(InterruptRequest irq) noexcept {
    return static_cast<uint8_t>(INTERRUPT_VECTOR_OFFSET + static_cast<uint8_t>(irq));
  }

  void initialize() noexcept;
  void mask(InterruptRequest irq) noexcept;
  void unmask(InterruptRequest irq) noexcept;
  void sendEndOfInterrupt(InterruptRequest irq) noexcept;
  void disable() noexcept;

}  // namespace arch::pic
