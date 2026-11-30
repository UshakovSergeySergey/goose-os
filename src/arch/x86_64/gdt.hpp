#pragma once

#include <stdint.h>
#include <stddef.h>

namespace arch {

  enum class SegmentSelector : uint16_t {
    Null = 0x00,
    KernelCode = 0x08,
    KernelData = 0x10,
    UserData = 0x18 | 3,
    UserCode = 0x20 | 3,
    Tss = 0x28,
  };

  constexpr uint16_t toUInt16(SegmentSelector selector) noexcept {
    return static_cast<uint16_t>(selector);
  }

  class GlobalDescriptorTable {
   public:
    GlobalDescriptorTable() noexcept = default;

    GlobalDescriptorTable(const GlobalDescriptorTable&) = delete;
    GlobalDescriptorTable& operator=(const GlobalDescriptorTable&) = delete;
    GlobalDescriptorTable(GlobalDescriptorTable&&) = delete;
    GlobalDescriptorTable& operator=(GlobalDescriptorTable&&) = delete;

    void initialize() noexcept;
    void setKernelStack(uint64_t stackTop) noexcept;

   private:
    // Standard 8-byte GDT entry for flat code and data segments.
    // In 64-bit mode, base and limit fields are ignored by the CPU - only two bytes matter:
    // 'access' (Ring 0/3 privilege level, code vs data) and 'granularity' (Long Mode 64-bit code flag).
    struct [[gnu::packed]] Descriptor {
      uint16_t limitLow;    // Ignored in 64-bit mode; kept for x86 legacy compatibility
      uint16_t baseLow;     // Ignored in 64-bit mode (flat model); kept for compatibility
      uint8_t baseMiddle;   // Ignored in 64-bit mode (flat model); kept for compatibility
      uint8_t access;       // Permissions & type: enabled (bit 7), Ring 0/3 (bits 6-5),
                            // normal/TSS (bit 4), code/data (bit 3)
      uint8_t granularity;  // Upper 4 bits: 64-bit code flag (bit 5 = 1 for code, 0 for data);
                            // lower 4 bits ignored in x64
      uint8_t baseHigh;     // Ignored in 64-bit mode (flat model); kept for compatibility
    };

    // Extended 16-byte GDT entry that registers the Task State Segment (TSS) with the CPU.
    // Whenever an interrupt or critical fault occurs in Ring 3, the CPU uses this descriptor
    // to locate the TSS in memory and switch to a safe, clean kernel stack (rsp0 or ist1)
    // before jumping to the interrupt handler - preventing user-space stack corruption from crashing the kernel.
    struct [[gnu::packed]] SystemDescriptor {
      uint16_t limitLow;    // Bits 15..0 of TSS size in bytes (sizeof(TaskStateSegment) - 1)
      uint16_t baseLow;     // Bits 15..0 of TSS virtual address
      uint8_t baseMiddle;   // Bits 23..16 of TSS virtual address
      uint8_t access;       // Always 0x89: enabled (bit 7), Ring 0 (bits 6-5), system TSS type (0x9)
      uint8_t granularity;  // Lower 4 bits: bits 19..16 of TSS size; upper 4 bits: 0
      uint8_t baseHigh;     // Bits 31..24 of TSS virtual address
      uint32_t baseUpper;   // Bits 63..32 of TSS virtual address (extended for 64-bit pointers)
      uint32_t reserved;    // Must be 0 (reserved by x86_64 spec)
    };

    // The complete Global Descriptor Table layout.
    // Note: userData (0x18) MUST precede userCode (0x20) as required by the x86_64 sysret instruction.
    struct [[gnu::packed]] Table {
      Descriptor nullEntry;
      Descriptor kernelCode;
      Descriptor kernelData;
      Descriptor userData;
      Descriptor userCode;
      SystemDescriptor tss;
    };

    // Hardware 104-byte Task State Segment (TSS) read-only lookup table for the CPU.
    // The CPU never writes saved registers here; instead, on an interrupt from Ring 3 or a critical fault,
    // it reads a clean kernel stack pointer (rsp0 or ist1..7) from this struct and switches RSP to it
    // before pushing the interrupted program's state onto that stack.
    struct [[gnu::packed]] TaskStateSegment {
      uint32_t reserved0;   // Must be 0 (reserved by x86_64 spec)
      uint64_t rsp0;        // Kernel stack top switched to when an interrupt occurs in Ring 3
      uint64_t rsp1;        // Unused in x86_64 (legacy Ring 1 stack)
      uint64_t rsp2;        // Unused in x86_64 (legacy Ring 2 stack)
      uint64_t reserved1;   // Must be 0 (reserved by x86_64 spec)
      uint64_t ist1;        // Dedicated emergency stack for critical faults (e.g., Double Fault #DF)
      uint64_t ist2;        // Unused additional emergency stack slot (same mechanism as ist1)
      uint64_t ist3;        // Unused additional emergency stack slot
      uint64_t ist4;        // Unused additional emergency stack slot
      uint64_t ist5;        // Unused additional emergency stack slot
      uint64_t ist6;        // Unused additional emergency stack slot
      uint64_t ist7;        // Unused additional emergency stack slot
      uint64_t reserved2;   // Must be 0 (reserved by x86_64 spec)
      uint16_t reserved3;   // Must be 0 (reserved by x86_64 spec)
      uint16_t iopbOffset;  // I/O Permission Bitmap offset (set to sizeof(TaskStateSegment) to block Ring 3 port I/O)
    };

    struct [[gnu::packed]] Pointer {
      uint16_t limit;
      uint64_t base;
    };

    static constexpr size_t DOUBLE_FAULT_STACK_SIZE = 8192;

    static constexpr Descriptor makeSegment(uint8_t access, uint8_t flags) noexcept;
    static constexpr SystemDescriptor makeTssDescriptor(uint64_t base, uint32_t limit) noexcept;

    // 16-byte alignment overrides [[gnu::packed]]'s 1-byte alignment: keeps GDT/TSS cache-line friendly
    // and satisfies the x86_64 ABI 16-byte stack alignment required for mDoubleFaultStack.
    alignas(16) Table mTable{};
    alignas(16) TaskStateSegment mTaskStateSegment{};
    alignas(16) uint8_t mDoubleFaultStack[DOUBLE_FAULT_STACK_SIZE]{};
  };

}  // namespace arch
