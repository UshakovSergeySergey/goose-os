#pragma once

#include <stdint.h>
#include <stddef.h>

namespace arch {

  // CPU register snapshot pushed onto the stack when an interrupt or exception occurs.
  // Layout matches the exact reverse push order in isr.S so C++ handlers can inspect or modify registers.
  struct [[gnu::packed]] InterruptFrame {
    // Pushed by isrCommonStub (general-purpose registers)
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rbp;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;

    // Pushed by per-vector ISR stub
    uint64_t interruptVectorNumber;
    uint64_t errorCode;

    // Pushed automatically by the x86_64 CPU on interrupt entry
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
  };

  using InterruptHandler = void (*)(InterruptFrame& frame) noexcept;

  class InterruptDescriptorTable {
   public:
    static void initialize() noexcept;
    static void registerHandler(uint8_t interruptVector, InterruptHandler handler) noexcept;
    static void unregisterHandler(uint8_t interruptVector) noexcept;
    static void handleInterrupt(InterruptFrame& frame) noexcept;
    static void invalidate() noexcept;

    static constexpr size_t INTERRUPT_COUNT = 256;

   private:
    // 16-byte x86_64 IDT Gate Descriptor pointing to an assembly ISR (Interrupt Service Routine) entry stub.
    struct [[gnu::packed]] GateDescriptor {
      uint16_t offsetLow;        // Bits 15..0 of ISR handler virtual address
      uint16_t segmentSelector;  // Kernel code segment selector in GDT (0x08)
      uint8_t ist;               // Bits 2..0: TSS Interrupt Stack Table index (0 = none, 1..7 = IST1..7)
      uint8_t typeAttributes;    // Gate type & flags: Present (bit 7), DPL (bits 6..5), Interrupt Gate (0xE)
      uint16_t offsetMiddle;     // Bits 31..16 of ISR handler virtual address
      uint32_t offsetHigh;       // Bits 63..32 of ISR handler virtual address
      uint32_t reserved;         // Must be 0 (reserved by x86_64 spec)
    };

    static GateDescriptor makeGate(uint64_t handlerAddress, uint8_t typeAttributes, uint8_t istIndex = 0) noexcept;

    // Hardware IDT table read directly by the CPU (256 x 16 bytes = 4 KiB).
    // Each entry points to a low-level assembly stub (isrStub0..255) that saves CPU registers,
    // calls the C++ dispatcher, restores registers, and executes 'iretq'.
    // 16-byte alignment overrides [[gnu::packed]]'s 1-byte alignment so no descriptor crosses a cache line.
    alignas(16) static inline GateDescriptor mEntries[INTERRUPT_COUNT]{};

    // High-level C++ callback table registered dynamically by drivers and kernel subsystems
    // (e.g., PIT timer, PS/2 keyboard, scheduler), invoked after the assembly stub builds InterruptFrame.
    static inline InterruptHandler mHandlers[INTERRUPT_COUNT]{};
  };

}  // namespace arch
