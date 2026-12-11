#pragma once

#include <stdint.h>

namespace drivers {

  enum class KeyCode : uint16_t {
    // clang-format off

    Unknown = 0,

    // Letters
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

    // Top row digits
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,

    // Punctuation & symbols
    Grave, Minus, Equal, LeftBracket, RightBracket, Backslash,
    Semicolon, Apostrophe, Comma, Period, Slash, NonUSBackslash,

    // Control & whitespace
    Escape, Tab, CapsLock, Enter, Backspace, Space,

    // Modifiers
    LeftShift, RightShift,
    LeftCtrl, RightCtrl,
    LeftAlt, RightAlt,
    LeftSuper, RightSuper,
    Menu,

    // Function keys
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

    // Navigation & editing
    Insert, Delete, Home, End, PageUp, PageDown,
    Up, Down, Left, Right,

    // Lock keys & system
    NumLock, ScrollLock, PrintScreen, Pause,

    // Numpad
    Numpad0, Numpad1, Numpad2, Numpad3, Numpad4,
    Numpad5, Numpad6, Numpad7, Numpad8, Numpad9,
    NumpadDecimal, NumpadDivide, NumpadMultiply,
    NumpadMinus, NumpadPlus, NumpadEnter,

    // clang-format on
  };

  enum class KeyModifier : uint8_t {
    None = 0,
    Shift = 1 << 0,
    Ctrl = 1 << 1,
    Alt = 1 << 2,
    Super = 1 << 3,
    CapsLock = 1 << 4,
    NumLock = 1 << 5,
    ScrollLock = 1 << 6,
  };

  constexpr KeyModifier operator|(KeyModifier lhs, KeyModifier rhs) noexcept {
    return static_cast<KeyModifier>(static_cast<uint8_t>(lhs) | static_cast<uint8_t>(rhs));
  }

  constexpr KeyModifier operator&(KeyModifier lhs, KeyModifier rhs) noexcept {
    return static_cast<KeyModifier>(static_cast<uint8_t>(lhs) & static_cast<uint8_t>(rhs));
  }

  constexpr KeyModifier operator~(KeyModifier modifier) noexcept {
    return static_cast<KeyModifier>(~static_cast<uint8_t>(modifier));
  }

  constexpr KeyModifier& operator|=(KeyModifier& lhs, KeyModifier rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
  }

  constexpr KeyModifier& operator&=(KeyModifier& lhs, KeyModifier rhs) noexcept {
    lhs = lhs & rhs;
    return lhs;
  }

  constexpr bool hasModifier(KeyModifier mask, KeyModifier flag) noexcept {
    return (mask & flag) != KeyModifier::None;
  }

  struct KeyEvent {
    KeyCode code = KeyCode::Unknown;
    char ascii = '\0';
    KeyModifier modifiers = KeyModifier::None;
    bool pressed = false;
  };

}  // namespace drivers
