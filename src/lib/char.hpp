#pragma once

namespace lib {

  constexpr bool isSpace(char ch) noexcept {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
  }

  constexpr bool isAlpha(char ch) noexcept {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
  }

  constexpr bool isDigit(char ch) noexcept {
    return ch >= '0' && ch <= '9';
  }

  constexpr bool isAlphaNumeric(char ch) noexcept {
    return isAlpha(ch) || isDigit(ch);
  }

  constexpr bool isWordChar(char ch) noexcept {
    return isAlphaNumeric(ch) || ch == '_';
  }

  constexpr bool isPrintable(char ch) noexcept {
    return ch >= ' ' && ch <= '~';
  }

}  // namespace lib
