#pragma once

#include <stdint.h>

namespace arch {

  // 10-byte pseudo-descriptor loaded into GDTR (via lgdt) or IDTR (via lidt).
  struct [[gnu::packed]] DescriptorTablePointer {
    uint16_t limit;  // Table size in bytes minus 1
    uint64_t base;   // Linear virtual base address of the table
  };

  static_assert(sizeof(DescriptorTablePointer) == 10);

}  // namespace arch
