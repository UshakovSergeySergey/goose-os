#pragma once

#include <stdint.h>
#include <stddef.h>
#include "arch/x86_64/idt.hpp"

namespace gfx {

  class PanicScreen {
   public:
    static inline constexpr uint32_t BG_DARK_RED = 0x00450808;    // Deep panic red background
    static inline constexpr uint32_t FG_WHITE = 0x00FFFFFF;       // Bright white (goose body & register values)
    static inline constexpr uint32_t FG_GOLD = 0x00FFD700;        // Gold/yellow (headers & horizontal dividers)
    static inline constexpr uint32_t FG_ORANGE = 0x00FF8C00;      // Orange (goose beak & feet)
    static inline constexpr uint32_t FG_SILVER = 0x00B8C8D8;      // Steel silver (knife blade)
    static inline constexpr uint32_t FG_CYAN_LABEL = 0x0088C0D0;  // Soft cyan (register names)
    static inline constexpr uint32_t FG_MUTED = 0x00E0A0A0;       // Muted warm tone (footer hints)

    static bool canRender() noexcept;
    static void render(const char* message, const arch::InterruptFrame* frame) noexcept;

   private:
    static inline constexpr size_t HEADER_HEIGHT = 3;
    static inline constexpr size_t BODY_HEIGHT = 24;
    static inline constexpr size_t FOOTER_HEIGHT = 7;
    static inline constexpr size_t SECTION_GAP = 2;

    static inline constexpr size_t REGISTER_PANEL_WIDTH = 58;
    static inline constexpr size_t GOOSE_PANEL_WIDTH = 80;
    static inline constexpr size_t COLUMN_GAP = 2;

    static inline constexpr size_t LAYOUT_WIDTH = REGISTER_PANEL_WIDTH + COLUMN_GAP + GOOSE_PANEL_WIDTH;
    static inline constexpr size_t LAYOUT_HEIGHT =
        HEADER_HEIGHT + SECTION_GAP + BODY_HEIGHT + SECTION_GAP + FOOTER_HEIGHT;

    static void drawHeader(size_t x, size_t y, bool isCpuException) noexcept;
    static void drawRegisters(size_t x, size_t y, const char* message, const arch::InterruptFrame* frame) noexcept;
    static void drawGoose(size_t x, size_t y) noexcept;
    static void drawFooter(size_t x, size_t y) noexcept;

    static void drawHorizontalRule(size_t x, size_t y, size_t length, char ch) noexcept;
    static void drawRegister(size_t x, size_t y, const char* label, uint64_t value) noexcept;
    static void drawRegisterPair(
        size_t x, size_t y, const char* label1, uint64_t value1, const char* label2, uint64_t value2) noexcept;
  };

}  // namespace gfx
