#include "arch/x86_64/cpu.hpp"
#include "lib/string.hpp"
#include "arch/x86_64/port.hpp"
#include "arch/x86_64/idt.hpp"
#include <stdint.h>

namespace {

  struct CpuIdResult {
    uint32_t eax = 0;
    uint32_t ebx = 0;
    uint32_t ecx = 0;
    uint32_t edx = 0;
  };

  CpuIdResult cpuid(uint32_t leaf, uint32_t subleaf = 0) noexcept {
    CpuIdResult result{};
    asm volatile("cpuid"
                 : "=a"(result.eax), "=b"(result.ebx), "=c"(result.ecx), "=d"(result.edx)
                 : "a"(leaf), "c"(subleaf));
    return result;
  }

  void writeRegBytes(char* destination, size_t& offset, uint32_t reg) noexcept {
    for (size_t byte = 0; byte < 4; ++byte) {
      destination[offset++] = static_cast<char>((reg >> (byte * 8)) & 0xFF);
    }
  }

}  // namespace

namespace arch::cpu {

  [[noreturn]] void reboot() noexcept {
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

  CpuInfo queryInfo() noexcept {
    constexpr uint32_t CPUID_VENDOR_LEAF = 0x00000000;
    constexpr uint32_t CPUID_FEATURES_LEAF = 0x00000001;
    constexpr uint32_t CPUID_EXTENDED_MAX_LEAF = 0x80000000;
    constexpr uint32_t CPUID_BRAND_STRING_START = 0x80000002;
    constexpr uint32_t CPUID_BRAND_STRING_END = 0x80000004;

    CpuInfo cpuInfo{};

    // Extract Vendor ID (EBX -> EDX -> ECX)
    const auto vendorRegs = cpuid(CPUID_VENDOR_LEAF);
    size_t vendorOffset = 0;
    writeRegBytes(cpuInfo.vendor, vendorOffset, vendorRegs.ebx);
    writeRegBytes(cpuInfo.vendor, vendorOffset, vendorRegs.edx);
    writeRegBytes(cpuInfo.vendor, vendorOffset, vendorRegs.ecx);
    cpuInfo.vendor[12] = '\0';

    // Extract Processor Brand String (48 bytes across 0x80000002..0x80000004)
    const auto extMax = cpuid(CPUID_EXTENDED_MAX_LEAF);
    if (extMax.eax >= CPUID_BRAND_STRING_END) {
      char rawBrand[49]{};
      size_t brandOffset = 0;
      for (uint32_t leaf = CPUID_BRAND_STRING_START; leaf <= CPUID_BRAND_STRING_END; ++leaf) {
        const auto part = cpuid(leaf);
        writeRegBytes(rawBrand, brandOffset, part.eax);
        writeRegBytes(rawBrand, brandOffset, part.ebx);
        writeRegBytes(rawBrand, brandOffset, part.ecx);
        writeRegBytes(rawBrand, brandOffset, part.edx);
      }
      rawBrand[48] = '\0';
      lib::copyString(cpuInfo.model, lib::trimLeft(rawBrand));
    } else {
      lib::copyString(cpuInfo.model, "Unknown");
    }

    // Extract hardware feature flags
    const auto features = cpuid(CPUID_FEATURES_LEAF);
    cpuInfo.features = CpuFeatures{
      // clang-format off
      .apic       = (features.edx & (1u <<  9)) != 0,
      .mmx        = (features.edx & (1u << 23)) != 0,
      .sse        = (features.edx & (1u << 25)) != 0,
      .sse2       = (features.edx & (1u << 26)) != 0,
      .sse3       = (features.ecx & (1u <<  0)) != 0,
      .ssse3      = (features.ecx & (1u <<  9)) != 0,
      .sse41      = (features.ecx & (1u << 19)) != 0,
      .sse42      = (features.ecx & (1u << 20)) != 0,
      .avx        = (features.ecx & (1u << 28)) != 0,
      .hypervisor = (features.ecx & (1u << 31)) != 0,
      // clang-format on
    };

    return cpuInfo;
  }

}  // namespace arch::cpu
