#pragma once

#include "lib/char.hpp"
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

  constexpr const char* trimLeft(const char* str) noexcept {
    if (str == nullptr) {
      return "";
    }

    while (*str != '\0' && isSpace(*str)) {
      ++str;
    }

    return str;
  }

  constexpr size_t copyString(char* destination, const char* source, size_t destinationCapacity) noexcept {
    if (destination == nullptr || destinationCapacity == 0) {
      return 0;
    }

    if (source == nullptr) {
      destination[0] = '\0';
      return 0;
    }

    size_t i = 0;
    while (i + 1 < destinationCapacity && source[i] != '\0') {
      destination[i] = source[i];
      ++i;
    }

    destination[i] = '\0';
    return i;
  }

  template <size_t N>
  constexpr size_t copyString(char (&destination)[N], const char* source) {
    return copyString(destination, source, N);
  }

}  // namespace lib
