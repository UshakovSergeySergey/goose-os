#pragma once

#include "arch/x86_64/idt.hpp"

namespace kernel {

  [[noreturn]] void panic(const char* message, const arch::InterruptFrame& frame) noexcept;
  [[noreturn]] void panic(const char* message) noexcept;

}  // namespace kernel
