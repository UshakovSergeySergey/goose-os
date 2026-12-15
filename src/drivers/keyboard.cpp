#include "drivers/keyboard.hpp"
#include "arch/x86_64/port.hpp"
#include "arch/x86_64/pic.hpp"
#include "arch/x86_64/idt.hpp"

namespace {

  namespace ps2 {

    // Special PS/2 protocol bytes

    constexpr uint8_t STATUS_OUTPUT_FULL = 0x01;

    constexpr uint8_t EXTENDED_E0 = 0xE0;
    constexpr uint8_t EXTENDED_E1 = 0xE1;
    constexpr uint8_t RELEASE_MASK = 0x80;

    constexpr uint8_t ACK = 0xFA;
    constexpr uint8_t RESEND = 0xFE;
    constexpr uint8_t ERROR_00 = 0x00;
    constexpr uint8_t ERROR_FF = 0xFF;

  }  // namespace ps2

  enum class ScanCode : uint8_t {
    Enter = 0x1C,
    LeftCtrl = 0x1D,
    LeftShift = 0x2A,
    Slash = 0x35,
    RightShift = 0x36,
    NumpadMultiply = 0x37,
    LeftAlt = 0x38,
    Numpad7 = 0x47,
    Numpad8 = 0x48,
    Numpad9 = 0x49,
    Numpad4 = 0x4B,
    Numpad6 = 0x4D,
    Numpad1 = 0x4F,
    Numpad2 = 0x50,
    Numpad3 = 0x51,
    Numpad0 = 0x52,
    NumpadDecimal = 0x53,
    LeftSuper = 0x5B,
    RightSuper = 0x5C,
    Menu = 0x5D
  };

  constexpr drivers::KeyCode translateExtendedScancode(ScanCode scanCode) noexcept {
    // clang-format off
    switch (scanCode) {
      case ScanCode::Enter:           return drivers::KeyCode::NumpadEnter;
      case ScanCode::LeftCtrl:        return drivers::KeyCode::RightCtrl;
      case ScanCode::Slash:           return drivers::KeyCode::NumpadDivide;
      case ScanCode::NumpadMultiply:  return drivers::KeyCode::PrintScreen;
      case ScanCode::LeftAlt:         return drivers::KeyCode::RightAlt;
      case ScanCode::Numpad7:         return drivers::KeyCode::Home;
      case ScanCode::Numpad8:         return drivers::KeyCode::Up;
      case ScanCode::Numpad9:         return drivers::KeyCode::PageUp;
      case ScanCode::Numpad4:         return drivers::KeyCode::Left;
      case ScanCode::Numpad6:         return drivers::KeyCode::Right;
      case ScanCode::Numpad1:         return drivers::KeyCode::End;
      case ScanCode::Numpad2:         return drivers::KeyCode::Down;
      case ScanCode::Numpad3:         return drivers::KeyCode::PageDown;
      case ScanCode::Numpad0:         return drivers::KeyCode::Insert;
      case ScanCode::NumpadDecimal:   return drivers::KeyCode::Delete;
      case ScanCode::LeftSuper:       return drivers::KeyCode::LeftSuper;
      case ScanCode::RightSuper:      return drivers::KeyCode::RightSuper;
      case ScanCode::Menu:            return drivers::KeyCode::Menu;
      default:                        return drivers::KeyCode::Unknown;
    }
    // clang-format on
  }

  // Scan Code Set 1 -> KeyCode (standard single-byte codes 0x00..0x58)
  constexpr drivers::KeyCode BASE_SCANCODE_MAP[0x59] = {
    drivers::KeyCode::Unknown,         // 0x00
    drivers::KeyCode::Escape,          // 0x01
    drivers::KeyCode::Num1,            // 0x02
    drivers::KeyCode::Num2,            // 0x03
    drivers::KeyCode::Num3,            // 0x04
    drivers::KeyCode::Num4,            // 0x05
    drivers::KeyCode::Num5,            // 0x06
    drivers::KeyCode::Num6,            // 0x07
    drivers::KeyCode::Num7,            // 0x08
    drivers::KeyCode::Num8,            // 0x09
    drivers::KeyCode::Num9,            // 0x0A
    drivers::KeyCode::Num0,            // 0x0B
    drivers::KeyCode::Minus,           // 0x0C
    drivers::KeyCode::Equal,           // 0x0D
    drivers::KeyCode::Backspace,       // 0x0E
    drivers::KeyCode::Tab,             // 0x0F
    drivers::KeyCode::Q,               // 0x10
    drivers::KeyCode::W,               // 0x11
    drivers::KeyCode::E,               // 0x12
    drivers::KeyCode::R,               // 0x13
    drivers::KeyCode::T,               // 0x14
    drivers::KeyCode::Y,               // 0x15
    drivers::KeyCode::U,               // 0x16
    drivers::KeyCode::I,               // 0x17
    drivers::KeyCode::O,               // 0x18
    drivers::KeyCode::P,               // 0x19
    drivers::KeyCode::LeftBracket,     // 0x1A
    drivers::KeyCode::RightBracket,    // 0x1B
    drivers::KeyCode::Enter,           // 0x1C
    drivers::KeyCode::LeftCtrl,        // 0x1D
    drivers::KeyCode::A,               // 0x1E
    drivers::KeyCode::S,               // 0x1F
    drivers::KeyCode::D,               // 0x20
    drivers::KeyCode::F,               // 0x21
    drivers::KeyCode::G,               // 0x22
    drivers::KeyCode::H,               // 0x23
    drivers::KeyCode::J,               // 0x24
    drivers::KeyCode::K,               // 0x25
    drivers::KeyCode::L,               // 0x26
    drivers::KeyCode::Semicolon,       // 0x27
    drivers::KeyCode::Apostrophe,      // 0x28
    drivers::KeyCode::Grave,           // 0x29
    drivers::KeyCode::LeftShift,       // 0x2A
    drivers::KeyCode::Backslash,       // 0x2B
    drivers::KeyCode::Z,               // 0x2C
    drivers::KeyCode::X,               // 0x2D
    drivers::KeyCode::C,               // 0x2E
    drivers::KeyCode::V,               // 0x2F
    drivers::KeyCode::B,               // 0x30
    drivers::KeyCode::N,               // 0x31
    drivers::KeyCode::M,               // 0x32
    drivers::KeyCode::Comma,           // 0x33
    drivers::KeyCode::Period,          // 0x34
    drivers::KeyCode::Slash,           // 0x35
    drivers::KeyCode::RightShift,      // 0x36
    drivers::KeyCode::NumpadMultiply,  // 0x37
    drivers::KeyCode::LeftAlt,         // 0x38
    drivers::KeyCode::Space,           // 0x39
    drivers::KeyCode::CapsLock,        // 0x3A
    drivers::KeyCode::F1,              // 0x3B
    drivers::KeyCode::F2,              // 0x3C
    drivers::KeyCode::F3,              // 0x3D
    drivers::KeyCode::F4,              // 0x3E
    drivers::KeyCode::F5,              // 0x3F
    drivers::KeyCode::F6,              // 0x40
    drivers::KeyCode::F7,              // 0x41
    drivers::KeyCode::F8,              // 0x42
    drivers::KeyCode::F9,              // 0x43
    drivers::KeyCode::F10,             // 0x44
    drivers::KeyCode::NumLock,         // 0x45
    drivers::KeyCode::ScrollLock,      // 0x46
    drivers::KeyCode::Numpad7,         // 0x47
    drivers::KeyCode::Numpad8,         // 0x48
    drivers::KeyCode::Numpad9,         // 0x49
    drivers::KeyCode::NumpadMinus,     // 0x4A
    drivers::KeyCode::Numpad4,         // 0x4B
    drivers::KeyCode::Numpad5,         // 0x4C
    drivers::KeyCode::Numpad6,         // 0x4D
    drivers::KeyCode::NumpadPlus,      // 0x4E
    drivers::KeyCode::Numpad1,         // 0x4F
    drivers::KeyCode::Numpad2,         // 0x50
    drivers::KeyCode::Numpad3,         // 0x51
    drivers::KeyCode::Numpad0,         // 0x52
    drivers::KeyCode::NumpadDecimal,   // 0x53
    drivers::KeyCode::PrintScreen,     // 0x54 (SysRq)
    drivers::KeyCode::Unknown,         // 0x55
    drivers::KeyCode::NonUSBackslash,  // 0x56 (ISO extra key)
    drivers::KeyCode::F11,             // 0x57
    drivers::KeyCode::F12,             // 0x58
  };

}  // namespace

namespace drivers {

  void Keyboard::initialize() noexcept {
    mEventBuffer.clear();
    mModifiers = KeyModifier::None;
    mExtendedPrefix = false;
    mIgnoreBytes = 0;

    // Drain any stale bytes sitting in the PS/2 output buffer
    while ((arch::port::read<uint8_t>(STATUS_PORT) & ps2::STATUS_OUTPUT_FULL) != 0) {
      arch::port::read<uint8_t>(DATA_PORT);
    }

    arch::InterruptDescriptorTable::registerHandler(  //
        arch::pic::toInterruptVector(arch::pic::InterruptRequest::Keyboard),
        [](arch::InterruptFrame&) noexcept {
          handleInterrupt();
          arch::pic::sendEndOfInterrupt(arch::pic::InterruptRequest::Keyboard);
        }  //
    );

    arch::pic::unmask(arch::pic::InterruptRequest::Keyboard);
  }

  void Keyboard::handleInterrupt() noexcept {
    while ((arch::port::read<uint8_t>(STATUS_PORT) & ps2::STATUS_OUTPUT_FULL) != 0) {
      const uint8_t rawByte = arch::port::read<uint8_t>(DATA_PORT);

      // Handle multi-byte sequences (e.g. 6-byte Pause/Break starting with 0xE1)
      if (mIgnoreBytes > 0) {
        // Reset sequence if a new prefix or reset byte arrives mid-packet
        if (rawByte == ps2::EXTENDED_E0 || rawByte == ps2::EXTENDED_E1) {
          mIgnoreBytes = 0;
        } else {
          --mIgnoreBytes;
          continue;
        }
      }

      // Filter PS/2 protocol status/response bytes.
      // Note: 0xAA in Scan Code Set 1 is LeftShift release (0x2A | 0x80), so it must not be ignored here.
      if (rawByte == ps2::ACK || rawByte == ps2::RESEND || rawByte == ps2::ERROR_00 || rawByte == ps2::ERROR_FF) {
        mExtendedPrefix = false;
        continue;
      }

      if (rawByte == ps2::EXTENDED_E0) {
        mExtendedPrefix = true;
        continue;
      }

      if (rawByte == ps2::EXTENDED_E1) {
        // Pause/Break sends 0xE1 0x1D 0x45 0xE1 0x9D 0xC5; emit Pause press and skip remaining 5 bytes
        mExtendedPrefix = false;
        mIgnoreBytes = 5;
        mEventBuffer.push(KeyEvent{ //
                                    .code = KeyCode::Pause,
                                    .ascii = '\0',
                                    .modifiers = mModifiers,
                                    .pressed = true });
        continue;
      }

      const bool pressed = (rawByte & ps2::RELEASE_MASK) == 0;
      const uint8_t makeCode = rawByte & ~ps2::RELEASE_MASK;

      KeyCode code = KeyCode::Unknown;
      if (mExtendedPrefix) {
        mExtendedPrefix = false;
        const auto extendedScanCode = static_cast<ScanCode>(makeCode);
        // Ignore fake LeftShift/RightShift (0x2A / 0x36) sent around PrintScreen and NumLock navigation keys
        if (extendedScanCode == ScanCode::LeftShift || extendedScanCode == ScanCode::RightShift) {
          continue;
        }
        code = translateExtendedScancode(extendedScanCode);
      } else if (makeCode < (sizeof(BASE_SCANCODE_MAP) / sizeof(BASE_SCANCODE_MAP[0]))) {
        code = BASE_SCANCODE_MAP[makeCode];
      }

      if (code == KeyCode::Unknown) {
        continue;
      }

      updateModifiers(code, pressed);

      const char ascii = pressed ? translateToAscii(code, mModifiers) : '\0';

      mEventBuffer.push(KeyEvent{
          .code = code,
          .ascii = ascii,
          .modifiers = mModifiers,
          .pressed = pressed,
      });
    }
  }

  bool Keyboard::hasEvents() noexcept {
    return !mEventBuffer.isEmpty();
  }

  bool Keyboard::pollEvent(KeyEvent& outEvent) noexcept {
    return mEventBuffer.pop(outEvent);
  }

  char Keyboard::readChar() noexcept {
    KeyEvent event{};
    while (pollEvent(event)) {
      if (event.pressed && event.ascii != '\0') {
        return event.ascii;
      }
    }
    return '\0';
  }

  KeyModifier Keyboard::modifiers() noexcept {
    return mModifiers;
  }

  bool Keyboard::isShiftPressed() noexcept {
    return hasModifier(mModifiers, KeyModifier::Shift);
  }

  bool Keyboard::isCtrlPressed() noexcept {
    return hasModifier(mModifiers, KeyModifier::Ctrl);
  }

  bool Keyboard::isAltPressed() noexcept {
    return hasModifier(mModifiers, KeyModifier::Alt);
  }

  char Keyboard::translateToAscii(KeyCode code, KeyModifier activeModifiers) noexcept {
    const bool shift = hasModifier(activeModifiers, KeyModifier::Shift);
    const bool capsLock = hasModifier(activeModifiers, KeyModifier::CapsLock);
    const bool numLock = hasModifier(activeModifiers, KeyModifier::NumLock);

    const bool upperAlpha = shift ^ capsLock;
    if (code >= KeyCode::A && code <= KeyCode::Z) {
      const char offset = static_cast<char>(static_cast<uint16_t>(code) - static_cast<uint16_t>(KeyCode::A));
      return static_cast<char>((upperAlpha ? 'A' : 'a') + offset);
    }

    switch (code) {
        // clang-format off
        case KeyCode::Num0:             return shift ? ')' : '0';
        case KeyCode::Num1:             return shift ? '!' : '1';
        case KeyCode::Num2:             return shift ? '@' : '2';
        case KeyCode::Num3:             return shift ? '#' : '3';
        case KeyCode::Num4:             return shift ? '$' : '4';
        case KeyCode::Num5:             return shift ? '%' : '5';
        case KeyCode::Num6:             return shift ? '^' : '6';
        case KeyCode::Num7:             return shift ? '&' : '7';
        case KeyCode::Num8:             return shift ? '*' : '8';
        case KeyCode::Num9:             return shift ? '(' : '9';

        case KeyCode::Grave:            return shift ? '~' : '`';
        case KeyCode::Minus:            return shift ? '_' : '-';
        case KeyCode::Equal:            return shift ? '+' : '=';
        case KeyCode::LeftBracket:      return shift ? '{' : '[';
        case KeyCode::RightBracket:     return shift ? '}' : ']';
        case KeyCode::Backslash:        return shift ? '|' : '\\';
        case KeyCode::Semicolon:        return shift ? ':' : ';';
        case KeyCode::Apostrophe:       return shift ? '"' : '\'';
        case KeyCode::Comma:            return shift ? '<' : ',';
        case KeyCode::Period:           return shift ? '>' : '.';
        case KeyCode::Slash:            return shift ? '?' : '/';
        case KeyCode::NonUSBackslash:   return shift ? '>' : '<';

        case KeyCode::Tab:              return '\t';
        case KeyCode::Enter:            return '\n';
        case KeyCode::Backspace:        return '\b';
        case KeyCode::Space:            return ' ';

        case KeyCode::Numpad0:          return (numLock && !shift) ? '0' : '\0';
        case KeyCode::Numpad1:          return (numLock && !shift) ? '1' : '\0';
        case KeyCode::Numpad2:          return (numLock && !shift) ? '2' : '\0';
        case KeyCode::Numpad3:          return (numLock && !shift) ? '3' : '\0';
        case KeyCode::Numpad4:          return (numLock && !shift) ? '4' : '\0';
        case KeyCode::Numpad5:          return (numLock && !shift) ? '5' : '\0';
        case KeyCode::Numpad6:          return (numLock && !shift) ? '6' : '\0';
        case KeyCode::Numpad7:          return (numLock && !shift) ? '7' : '\0';
        case KeyCode::Numpad8:          return (numLock && !shift) ? '8' : '\0';
        case KeyCode::Numpad9:          return (numLock && !shift) ? '9' : '\0';

        case KeyCode::NumpadDecimal:    return (numLock && !shift) ? '.' : '\0';
        case KeyCode::NumpadDivide:     return '/';
        case KeyCode::NumpadMultiply:   return '*';
        case KeyCode::NumpadMinus:      return '-';
        case KeyCode::NumpadPlus:       return '+';
        case KeyCode::NumpadEnter:      return '\n';

        default:                        return '\0';
        // clang-format on
    }
  }

  void Keyboard::updateModifiers(KeyCode code, bool pressed) noexcept {
    auto setHoldModifier = [pressed](KeyModifier flag) {
      if (pressed) {
        mModifiers |= flag;
      } else {
        mModifiers &= ~flag;
      }
    };

    auto toggleLockModifier = [pressed](KeyModifier flag) {
      if (!pressed) {
        return;
      }
      if (hasModifier(mModifiers, flag)) {
        mModifiers &= ~flag;
      } else {
        mModifiers |= flag;
      }
    };

    switch (code) {
      case KeyCode::LeftShift:
      case KeyCode::RightShift:
        setHoldModifier(KeyModifier::Shift);
        break;

      case KeyCode::LeftCtrl:
      case KeyCode::RightCtrl:
        setHoldModifier(KeyModifier::Ctrl);
        break;

      case KeyCode::LeftAlt:
      case KeyCode::RightAlt:
        setHoldModifier(KeyModifier::Alt);
        break;

      case KeyCode::LeftSuper:
      case KeyCode::RightSuper:
        setHoldModifier(KeyModifier::Super);
        break;

      case KeyCode::CapsLock:
        toggleLockModifier(KeyModifier::CapsLock);
        break;

      case KeyCode::NumLock:
        toggleLockModifier(KeyModifier::NumLock);
        break;

      case KeyCode::ScrollLock:
        toggleLockModifier(KeyModifier::ScrollLock);
        break;

      default:
        break;
    }
  }

}  // namespace drivers
