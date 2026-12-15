#pragma once

#include "drivers/key_event.hpp"
#include <stddef.h>

namespace kernel {

  class Shell {
   public:
    Shell() noexcept = default;

    [[noreturn]] void run() noexcept;

   private:
    void printPrompt() noexcept;
    void handleKeyEvent(const drivers::KeyEvent& event) noexcept;
    void insertChar(char ch) noexcept;
    void clearScreen() noexcept;
    void cancelLine() noexcept;
    void moveCursorToLineStart() noexcept;
    void moveCursorToLineEnd() noexcept;
    void moveCursorByWordLeft() noexcept;
    void moveCursorByWordRight() noexcept;
    void moveCursorByCharLeft() noexcept;
    void moveCursorByCharRight() noexcept;
    void setCursorPosition(size_t targetPosition) noexcept;
    void moveCursor(ptrdiff_t direction, bool byWord) noexcept;
    void handleBackspace() noexcept;
    void handleDelete() noexcept;
    void deleteCharAtCursor() noexcept;
    void syncScreenCursor() noexcept;
    void redrawFromCursor(size_t previousRenderedLength) noexcept;
    void handleEnter() noexcept;
    void recordHistory(const char* commandLine) noexcept;
    void executeCommand(const char* commandLine) noexcept;
    void navigateHistoryUp() noexcept;
    void navigateHistoryDown() noexcept;
    void restoreHistoryEntry() noexcept;
    void replaceInputCommandLine(const char* newCommandLine) noexcept;
    void toggleOverwriteMode() noexcept;
    void handleTabCompletion() noexcept;

    static inline constexpr size_t MAX_LINE_LENGTH = 256;
    static inline constexpr size_t HISTORY_CAPACITY = 16;

    bool mOverwriteMode = false;

    char mLineBuffer[MAX_LINE_LENGTH]{};
    char mDraftBuffer[MAX_LINE_LENGTH]{};
    size_t mLineLength = 0;
    size_t mCursorPosition = 0;
    size_t mInputStartColumn = 0;
    size_t mInputStartRow = 0;

    char mHistory[HISTORY_CAPACITY][MAX_LINE_LENGTH]{};
    size_t mHistoryCount = 0;
    size_t mNextHistorySlot = 0;
    size_t mHistoryBrowseOffset = 0;  // 0 means editing current line, [1; mHistoryCount] means browsing history

    struct KeyBinding {
      bool ctrl;
      drivers::KeyCode code;
      void (kernel::Shell::*action)() noexcept;
    };

    static const KeyBinding KEY_BINDINGS[];
  };

}  // namespace kernel
