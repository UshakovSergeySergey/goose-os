#include "arch/x86_64/pic.hpp"
#include "arch/x86_64/port.hpp"

namespace {

  constexpr uint16_t MASTER_COMMAND_PORT = 0x20;
  constexpr uint16_t MASTER_DATA_PORT = 0x21;
  constexpr uint16_t SLAVE_COMMAND_PORT = 0xA0;
  constexpr uint16_t SLAVE_DATA_PORT = 0xA1;

  // Initialization Command Words (ICW)
  constexpr uint8_t ICW1_INIT = 0x10;
  constexpr uint8_t ICW1_ICW4 = 0x01;
  constexpr uint8_t ICW4_8086 = 0x01;

  // End-of-Interrupt command
  constexpr uint8_t COMMAND_EOI = 0x20;

  // Mask bits: 1 = disabled (masked), 0 = enabled (unmasked)
  constexpr uint8_t MASK_ALL = 0xFF;
  constexpr uint8_t MASTER_INITIAL_MASK = static_cast<uint8_t>(~(1U << 2));  // Keep IRQ 2 (Cascade) unmasked

  void setLineMasked(arch::pic::InterruptRequest irq, bool masked) noexcept {
    const auto irqNumber = static_cast<uint8_t>(irq);
    const uint16_t dataPort = (irqNumber < 8) ? MASTER_DATA_PORT : SLAVE_DATA_PORT;
    const auto bitMask = static_cast<uint8_t>(1U << (irqNumber % 8));

    const uint8_t currentMask = arch::port::read<uint8_t>(dataPort);
    const uint8_t newMask = static_cast<uint8_t>(masked ? (currentMask | bitMask) : (currentMask & ~bitMask));

    arch::port::write<uint8_t>(dataPort, newMask);
    arch::port::wait();
  }

}  // namespace

namespace arch::pic {

  void initialize() noexcept {
    // Start initialization sequence in cascade mode (ICW1)
    port::write<uint8_t>(MASTER_COMMAND_PORT, ICW1_INIT | ICW1_ICW4);
    port::wait();
    port::write<uint8_t>(SLAVE_COMMAND_PORT, ICW1_INIT | ICW1_ICW4);
    port::wait();

    // Set vector offsets (ICW2): Master -> 32..39, Slave -> 40..47
    port::write<uint8_t>(MASTER_DATA_PORT, INTERRUPT_VECTOR_OFFSET);
    port::wait();
    port::write<uint8_t>(SLAVE_DATA_PORT, INTERRUPT_VECTOR_OFFSET + 8);
    port::wait();

    // Configure cascading (ICW3): Slave is wired to Master's IRQ 2 (bitmask 0x04), Slave cascade ID is 2
    port::write<uint8_t>(MASTER_DATA_PORT, 1U << 2);
    port::wait();
    port::write<uint8_t>(SLAVE_DATA_PORT, 2);
    port::wait();

    // Set 8086/88 mode (ICW4)
    port::write<uint8_t>(MASTER_DATA_PORT, ICW4_8086);
    port::wait();
    port::write<uint8_t>(SLAVE_DATA_PORT, ICW4_8086);
    port::wait();

    // Mask all IRQs initially, except IRQ 2 (Cascade) on Master so Slave IRQs can pass through
    port::write<uint8_t>(MASTER_DATA_PORT, MASTER_INITIAL_MASK);
    port::wait();
    port::write<uint8_t>(SLAVE_DATA_PORT, MASK_ALL);
    port::wait();
  }

  void mask(InterruptRequest irq) noexcept {
    setLineMasked(irq, true);
  }

  void unmask(InterruptRequest irq) noexcept {
    setLineMasked(irq, false);
  }

  void sendEndOfInterrupt(InterruptRequest irq) noexcept {
    const auto irqNumber = static_cast<uint8_t>(irq);
    if (irqNumber >= 8) {
      port::write<uint8_t>(SLAVE_COMMAND_PORT, COMMAND_EOI);
    }
    port::write<uint8_t>(MASTER_COMMAND_PORT, COMMAND_EOI);
  }

  void disable() noexcept {
    port::write<uint8_t>(MASTER_DATA_PORT, MASK_ALL);
    port::wait();
    port::write<uint8_t>(SLAVE_DATA_PORT, MASK_ALL);
    port::wait();
  }

}  // namespace arch::pic
