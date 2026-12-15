#pragma once

#include <stddef.h>

namespace kernel {

  struct ShellCommand {
    const char* name;
    const char* usage;
    const char* description;
    void (*handler)(const char* args) noexcept;
  };

  const ShellCommand* shellCommands() noexcept;
  size_t shellCommandCount() noexcept;

}  // namespace kernel
