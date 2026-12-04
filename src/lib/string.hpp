#pragma once

#include <stddef.h>

namespace lib {

  constexpr size_t stringLength(const char* str) noexcept {
    if (str == nullptr) {
      return 0;
    }

    size_t length = 0;
    while (str[length] != '\0') {
      ++length;
    }

    return length;
  }

}  // namespace lib
