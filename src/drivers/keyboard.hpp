#pragma once

#include <stddef.h>
#include <stdint.h>
#include "drivers/key_event.hpp"
#include "lib/ring_buffer.hpp"

namespace drivers {

  class Keyboard {
   public:
    static void initialize() noexcept;
    static void handleInterrupt() noexcept;

    static bool hasEvents() noexcept;
    static bool pollEvent(KeyEvent& outEvent) noexcept;
    static char readChar() noexcept;

    static KeyModifier modifiers() noexcept;
    static bool isShiftPressed() noexcept;
    static bool isCtrlPressed() noexcept;
    static bool isAltPressed() noexcept;

   private:
    static inline constexpr size_t EVENT_BUFFER_CAPACITY = 256;

    static inline constexpr uint16_t DATA_PORT = 0x60;
    static inline constexpr uint16_t STATUS_PORT = 0x64;

    static char translateToAscii(KeyCode code, KeyModifier activeModifiers) noexcept;
    static void updateModifiers(KeyCode code, bool pressed) noexcept;

    static inline lib::RingBuffer<KeyEvent, EVENT_BUFFER_CAPACITY> mEventBuffer{};
    static inline KeyModifier mModifiers = KeyModifier::None;
    static inline bool mExtendedPrefix = false;
    static inline uint8_t mIgnoreBytes = 0;
  };

}  // namespace drivers
