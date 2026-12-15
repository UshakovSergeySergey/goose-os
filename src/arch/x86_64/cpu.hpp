#pragma once

namespace arch::cpu {

  struct CpuFeatures {
    bool apic = false;
    bool mmx = false;
    bool sse = false;
    bool sse2 = false;
    bool sse3 = false;
    bool ssse3 = false;
    bool sse41 = false;
    bool sse42 = false;
    bool avx = false;
    bool hypervisor = false;
  };

  struct CpuInfo {
    char vendor[13]{};
    char model[49]{};
    CpuFeatures features{};
  };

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

  [[noreturn]] void reboot() noexcept;

  CpuInfo queryInfo() noexcept;

}  // namespace arch::cpu
