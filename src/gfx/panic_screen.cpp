#include "gfx/panic_screen.hpp"
#include "gfx/console.hpp"
#include "lib/string.hpp"

namespace {

  struct GooseRow {
    const char* knifePart;  // Steel silver knife blade
    const char* beakPart;   // Orange goose beak
    const char* bodyPart;   // White goose body or orange feet
    uint32_t bodyColor;
  };

  // clang-format off
  // Each line is 80 columns wide
  constexpr GooseRow GOOSE_ROWS[] = {
    { "", "", "                                                                 *@@@@+         ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                                              *@@@@@@@@         ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                                        .*@@@@@@@@@@@@@         ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                                 :%@@@@@@@@@@@@@@@@@@@*         ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                             @@@@@@@@@@@@@@@@@@@@@@@@@          ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                          @@@@@@@@@@@@@@@@@@@@@@@@@@@+          ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                        @@@@@@@@@@@@@@@@@@@@@@@@@@@@-           ", gfx::PanicScreen::FG_WHITE },
    { "   =@=          ", "   :@@@@@@@@@@@=      ", "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@:            ", gfx::PanicScreen::FG_WHITE },
    { "   %@@@@:       ", " .@@@@", "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@             ", gfx::PanicScreen::FG_WHITE },
    { "     @@@@@@.    ", ":###@@@@", "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@#           ", gfx::PanicScreen::FG_WHITE },
    { "       *@@@@@#  ", "*#####@@@@", "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@         ", gfx::PanicScreen::FG_WHITE },
    { "", "          :.+@######*+-", "          =@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@             ", gfx::PanicScreen::FG_WHITE },
    { "", "              :##@@@#", "             @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@             ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                 #@@@@@*          @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@           ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                   =@@@@%         @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@+          ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                      =-          +@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@          ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                   :@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@#:        ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                      =@@@@@@@@@@@@@@@@@@@@@@@@@@@@+::###=:     ", gfx::PanicScreen::FG_WHITE },
    { "", "", "                                      -##:                             -###.    ", gfx::PanicScreen::FG_ORANGE },
    { "", "", "                                   ::###.                             :####.    ", gfx::PanicScreen::FG_ORANGE },
    { "", "", "                              ::*######:                           :-######.    ", gfx::PanicScreen::FG_ORANGE },
    { "", "", "                            :#########-                            :*######     ", gfx::PanicScreen::FG_ORANGE },
    { "", "", "                             :*######-                              :#####*     ", gfx::PanicScreen::FG_ORANGE },
    { "", "", "                              ::::##:                                ::.:@:     ", gfx::PanicScreen::FG_ORANGE },
  };
  // clang-format on

}  // namespace

namespace gfx {

  bool PanicScreen::canRender() noexcept {
    return Console::isReady() && Console::maxColumns() >= LAYOUT_WIDTH && Console::maxRows() >= LAYOUT_HEIGHT;
  }

  void PanicScreen::render(const char* message, const arch::InterruptFrame* frame) noexcept {
    if (!canRender()) {
      return;
    }

    Console::setColors(FG_WHITE, BG_DARK_RED);
    Console::clear();

    // Equal margins on all four sides
    const size_t startX = (Console::maxColumns() - LAYOUT_WIDTH) / 2;
    const size_t startY = (Console::maxRows() - LAYOUT_HEIGHT) / 2;

    const size_t bodyY = startY + HEADER_HEIGHT + SECTION_GAP;
    const size_t footerY = bodyY + BODY_HEIGHT + SECTION_GAP;

    drawHeader(startX, startY, frame != nullptr);
    drawRegisters(startX, bodyY, message, frame);
    drawGoose(startX + REGISTER_PANEL_WIDTH + COLUMN_GAP, bodyY);
    drawFooter(startX, footerY);
  }

  void PanicScreen::drawHeader(size_t x, size_t y, bool isCpuException) noexcept {
    const char* title =
        isCpuException ? "=== KERNEL PANIC: UNHANDLED CPU EXCEPTION ===" : "=== KERNEL PANIC: FATAL KERNEL ERROR ===";
    const size_t titleLength = lib::stringLength(title);

    drawHorizontalRule(x, y, LAYOUT_WIDTH, '=');

    Console::setColors(FG_GOLD, BG_DARK_RED);
    Console::setCursor(x + (LAYOUT_WIDTH - titleLength) / 2, y + 1);
    Console::write(title);

    drawHorizontalRule(x, y + 2, LAYOUT_WIDTH, '=');
  }

  void PanicScreen::drawRegisters(size_t x, size_t y, const char* message, const arch::InterruptFrame* frame) noexcept {
    drawHorizontalRule(x, y, REGISTER_PANEL_WIDTH, '-');

    // Reason line
    const char* reason = (message != nullptr) ? message : "Unknown error";
    constexpr size_t MAX_REASON_LEN = REGISTER_PANEL_WIDTH - 19;
    Console::setCursor(x, y + 1);
    Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
    Console::write(frame != nullptr ? "Exception        : " : "Reason           : ");
    Console::setColors(FG_WHITE, BG_DARK_RED);
    for (size_t i = 0; reason[i] != '\0' && i < MAX_REASON_LEN; ++i) {
      Console::writeChar(reason[i]);
    }

    if (frame != nullptr) {
      Console::setCursor(x, y + 2);
      Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
      Console::write("Interrupt Vector : ");
      Console::setColors(FG_WHITE, BG_DARK_RED);
      Console::writeDec(frame->interruptVectorNumber);

      Console::setCursor(x, y + 3);
      Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
      Console::write("Error Code       : ");
      Console::setColors(FG_WHITE, BG_DARK_RED);
      Console::writeHex(frame->errorCode);
    } else {
      Console::setCursor(x, y + 2);
      Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
      Console::write("Trigger          : ");
      Console::setColors(FG_WHITE, BG_DARK_RED);
      Console::write("Software / Kernel Assertion");
    }

    drawHorizontalRule(x, y + 4, REGISTER_PANEL_WIDTH, '-');

    if (frame != nullptr) {
      drawRegisterPair(x, y + 5, "RIP    : ", frame->rip, "CS : ", frame->cs);
      drawRegisterPair(x, y + 6, "RSP    : ", frame->rsp, "SS : ", frame->ss);
      drawRegister(x, y + 7, "RFLAGS : ", frame->rflags);

      drawHorizontalRule(x, y + 8, REGISTER_PANEL_WIDTH, '-');

      drawRegisterPair(x, y + 9, "RAX : ", frame->rax, "R9  : ", frame->r9);
      drawRegisterPair(x, y + 10, "RBX : ", frame->rbx, "R10 : ", frame->r10);
      drawRegisterPair(x, y + 11, "RCX : ", frame->rcx, "R11 : ", frame->r11);
      drawRegisterPair(x, y + 12, "RDX : ", frame->rdx, "R12 : ", frame->r12);
      drawRegisterPair(x, y + 13, "RSI : ", frame->rsi, "R13 : ", frame->r13);
      drawRegisterPair(x, y + 14, "RDI : ", frame->rdi, "R14 : ", frame->r14);
      drawRegisterPair(x, y + 15, "RBP : ", frame->rbp, "R15 : ", frame->r15);
      drawRegister(x, y + 16, "R8  : ", frame->r8);

      drawHorizontalRule(x, y + 17, REGISTER_PANEL_WIDTH, '-');
    }

    // Bottom status note inside left column
    drawHorizontalRule(x, y + 19, REGISTER_PANEL_WIDTH, '-');

    Console::setCursor(x, y + 20);
    Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
    Console::write("[!] ");
    Console::setColors(FG_WHITE, BG_DARK_RED);
    Console::write("The goose took over the kernel.");

    Console::setCursor(x, y + 21);
    Console::write("    Please reset or power-cycle the machine manually.");

    drawHorizontalRule(x, y + 22, REGISTER_PANEL_WIDTH, '-');
  }

  void PanicScreen::drawGoose(size_t x, size_t y) noexcept {
    for (size_t row = 0; row < BODY_HEIGHT; ++row) {
      Console::setCursor(x, y + row);
      const auto& goose = GOOSE_ROWS[row];

      if (goose.knifePart[0] != '\0') {
        Console::setColors(FG_SILVER, BG_DARK_RED);
        Console::write(goose.knifePart);
      }

      if (goose.beakPart[0] != '\0') {
        Console::setColors(FG_ORANGE, BG_DARK_RED);
        Console::write(goose.beakPart);
      }

      Console::setColors(goose.bodyColor, BG_DARK_RED);
      Console::write(goose.bodyPart);
    }
  }

  void PanicScreen::drawFooter(size_t x, size_t y) noexcept {
    // clang-format off
    constexpr const char* SLOGAN_LINES[5] = {
      "#####  #####   ###    ###  #####   #   #   ###    ###    #   # ##### #   # ##### #####     ###  #   #    ###  ##### ##### ###  ###  #   #",
      "#   #  #      #   #  #     #       #   #  #   #  #       ##  # #     #   # #     #   #    #   # ##  #   #   # #   #   #    #  #   # ##  #",
      "#####  ####   #####  #     ####    # # #  #####   ###    # # # ####  #   # ####  #####    ##### # # #   #   # #####   #    #  #   # # # #",
      "#      #      #   #  #     #       ## ##  #   #      #   #  ## #      # #  #     #  #     #   # #  ##   #   # #       #    #  #   # #  ##",
      "#      #####  #   #   ###  #####   #   #  #   #   ###    #   # #####   #   ##### #   #    #   # #   #    ###  #       #   ###  ###  #   #",
    };
    // clang-format on

    drawHorizontalRule(x, y, LAYOUT_WIDTH, '=');

    Console::setColors(FG_WHITE, BG_DARK_RED);
    for (size_t line = 0; line < 5; ++line) {
      Console::setCursor(x + 1, y + 1 + line);
      Console::write(SLOGAN_LINES[line]);
    }

    drawHorizontalRule(x, y + 6, LAYOUT_WIDTH, '=');
  }

  void PanicScreen::drawHorizontalRule(size_t x, size_t y, size_t length, char ch) noexcept {
    Console::setColors(FG_GOLD, BG_DARK_RED);
    Console::setCursor(x, y);
    for (size_t i = 0; i < length; ++i) {
      Console::writeChar(ch);
    }
  }

  void PanicScreen::drawRegister(size_t x, size_t y, const char* label, uint64_t value) noexcept {
    Console::setCursor(x, y);
    Console::setColors(FG_CYAN_LABEL, BG_DARK_RED);
    Console::write(label);
    Console::setColors(FG_WHITE, BG_DARK_RED);
    Console::writeHex(value);
  }

  void PanicScreen::drawRegisterPair(
      size_t x, size_t y, const char* label1, uint64_t value1, const char* label2, uint64_t value2) noexcept {
    drawRegister(x, y, label1, value1);
    drawRegister(x + 31, y, label2, value2);
  }

}  // namespace gfx
