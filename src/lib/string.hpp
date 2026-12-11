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

  constexpr bool stringEquals(const char* lhs, const char* rhs) noexcept {
    if (lhs == nullptr || rhs == nullptr) {
      return lhs == rhs;
    }

    size_t i = 0;
    while (lhs[i] != '\0' && rhs[i] != '\0') {
      if (lhs[i] != rhs[i]) {
        return false;
      }
      ++i;
    }

    return lhs[i] == rhs[i];
  }

  constexpr bool startsWith(const char* str, const char* prefix) noexcept {
    if (str == nullptr || prefix == nullptr) {
      return false;
    }

    size_t i = 0;
    while (prefix[i] != '\0') {
      if (str[i] != prefix[i]) {
        return false;
      }
      ++i;
    }

    return true;
  }

}  // namespace lib
