#include "kernel/shell.hpp"
#include "kernel/shell_commands.hpp"
#include "gfx/console.hpp"
#include "drivers/keyboard.hpp"
#include "arch/x86_64/cpu.hpp"
#include "lib/char.hpp"
#include "lib/string.hpp"

namespace kernel {

  // Member Function Dispatch Table (using C++ pointer-to-member functions `void (Shell::*)()`).
  // Replaces nested switch/if chains with a read-only lookup table (.rodata) with zero heap
  // allocation or virtual dispatch overhead, which is ideal for a freestanding kernel.
  const Shell::KeyBinding Shell::KEY_BINDINGS[] = {
    // clang-format off
    { .ctrl = true,   .code = drivers::KeyCode::L,            .action = &kernel::Shell::clearScreen           },
    { .ctrl = true,   .code = drivers::KeyCode::C,            .action = &kernel::Shell::cancelLine            },
    { .ctrl = true,   .code = drivers::KeyCode::Left,         .action = &kernel::Shell::moveCursorByWordLeft  },
    { .ctrl = true,   .code = drivers::KeyCode::Right,        .action = &kernel::Shell::moveCursorByWordRight },
    { .ctrl = false,  .code = drivers::KeyCode::Enter,        .action = &kernel::Shell::handleEnter           },
    { .ctrl = false,  .code = drivers::KeyCode::NumpadEnter,  .action = &kernel::Shell::handleEnter           },
    { .ctrl = false,  .code = drivers::KeyCode::Backspace,    .action = &kernel::Shell::handleBackspace       },
    { .ctrl = false,  .code = drivers::KeyCode::Delete,       .action = &kernel::Shell::handleDelete          },
    { .ctrl = false,  .code = drivers::KeyCode::Tab,          .action = &kernel::Shell::handleTabCompletion   },
    { .ctrl = false,  .code = drivers::KeyCode::Left,         .action = &kernel::Shell::moveCursorByCharLeft  },
    { .ctrl = false,  .code = drivers::KeyCode::Right,        .action = &kernel::Shell::moveCursorByCharRight },
    { .ctrl = false,  .code = drivers::KeyCode::Home,         .action = &kernel::Shell::moveCursorToLineStart },
    { .ctrl = false,  .code = drivers::KeyCode::End,          .action = &kernel::Shell::moveCursorToLineEnd   },
    { .ctrl = false,  .code = drivers::KeyCode::Up,           .action = &kernel::Shell::navigateHistoryUp     },
    { .ctrl = false,  .code = drivers::KeyCode::Down,         .action = &kernel::Shell::navigateHistoryDown   },
    { .ctrl = false,  .code = drivers::KeyCode::Insert,       .action = &kernel::Shell::toggleOverwriteMode   },
    // clang-format on
  };

  void Shell::run() noexcept {
    gfx::Console::write("\nWelcome to GooseOS interactive shell!\n");
    gfx::Console::write("Type 'help' for a list of commands (Tab to autocomplete, Up/Down for history).\n\n");
    printPrompt();

    while (true) {
      drivers::KeyEvent event{};
      while (drivers::Keyboard::pollEvent(event)) {
        handleKeyEvent(event);
      }
      arch::cpu::waitForInterrupt();
    }
  }

  void Shell::printPrompt() noexcept {
    gfx::Console::write("goose> ");
    mInputStartColumn = gfx::Console::cursorColumn();
    mInputStartRow = gfx::Console::cursorRow();
  }

  void Shell::handleKeyEvent(const drivers::KeyEvent& event) noexcept {
    if (!event.pressed) {
      return;
    }

    const bool ctrl = drivers::hasModifier(event.modifiers, drivers::KeyModifier::Ctrl);

    for (const auto& binding : KEY_BINDINGS) {
      if (binding.ctrl == ctrl && binding.code == event.code) {
        (this->*binding.action)();
        return;
      }
    }

    if (!ctrl && event.ascii >= ' ' && event.ascii <= '~') {
      insertChar(event.ascii);
    }
  }

  void Shell::insertChar(char ch) noexcept {
    if (mOverwriteMode && mCursorPosition < mLineLength) {
      mLineBuffer[mCursorPosition] = ch;
      const size_t rowBefore = gfx::Console::cursorRow();
      gfx::Console::writeChar(ch);
      ++mCursorPosition;

      // If overwriting the last character at the bottom-right corner triggered scrollUp()
      if (mCursorPosition == mLineLength && gfx::Console::cursorColumn() == 0 &&
          rowBefore == gfx::Console::cursorRow()) {
        if (mInputStartRow > 0) {
          --mInputStartRow;
        }
      }

      syncScreenCursor();
      return;
    }

    if (mLineLength + 1 >= MAX_LINE_LENGTH) {
      return;
    }

    const size_t previousLength = mLineLength;
    for (size_t i = mLineLength; i > mCursorPosition; --i) {
      mLineBuffer[i] = mLineBuffer[i - 1];
    }
    mLineBuffer[mCursorPosition] = ch;
    ++mLineLength;
    mLineBuffer[mLineLength] = '\0';

    redrawFromCursor(previousLength);
    ++mCursorPosition;
    syncScreenCursor();
  }

  void Shell::clearScreen() noexcept {
    gfx::Console::clear();
    printPrompt();
    gfx::Console::write(mLineBuffer);
    syncScreenCursor();
  }

  void Shell::cancelLine() noexcept {
    moveCursorToLineEnd();
    gfx::Console::write("^C\n");
    mLineLength = 0;
    mCursorPosition = 0;
    mLineBuffer[0] = '\0';
    mDraftBuffer[0] = '\0';
    mHistoryBrowseOffset = 0;
    printPrompt();
  }

  void Shell::moveCursorToLineStart() noexcept {
    setCursorPosition(0);
  }

  void Shell::moveCursorToLineEnd() noexcept {
    setCursorPosition(mLineLength);
  }

  void Shell::moveCursorByWordLeft() noexcept {
    moveCursor(-1, true);
  }

  void Shell::moveCursorByWordRight() noexcept {
    moveCursor(1, true);
  }

  void Shell::moveCursorByCharLeft() noexcept {
    moveCursor(-1, false);
  }

  void Shell::moveCursorByCharRight() noexcept {
    moveCursor(1, false);
  }

  void Shell::setCursorPosition(size_t targetPosition) noexcept {
    if (targetPosition > mLineLength) {
      targetPosition = mLineLength;
    }
    mCursorPosition = targetPosition;
    syncScreenCursor();
  }

  void Shell::moveCursor(ptrdiff_t direction, bool byWord) noexcept {
    const ptrdiff_t limit = (direction < 0) ? 0 : static_cast<ptrdiff_t>(mLineLength);
    ptrdiff_t targetPosition = static_cast<ptrdiff_t>(mCursorPosition);

    if (targetPosition == limit) {
      return;
    }

    if (byWord) {
      const ptrdiff_t charOffset = (direction < 0) ? -1 : 0;
      while (targetPosition != limit && !lib::isWordChar(mLineBuffer[targetPosition + charOffset])) {
        targetPosition += direction;
      }
      while (targetPosition != limit && lib::isWordChar(mLineBuffer[targetPosition + charOffset])) {
        targetPosition += direction;
      }
    } else {
      targetPosition += direction;
    }

    setCursorPosition(static_cast<size_t>(targetPosition));
  }

  void Shell::handleBackspace() noexcept {
    if (mCursorPosition == 0) {
      return;
    }
    --mCursorPosition;
    deleteCharAtCursor();
  }

  void Shell::handleDelete() noexcept {
    if (mCursorPosition >= mLineLength) {
      return;
    }
    deleteCharAtCursor();
  }

  void Shell::deleteCharAtCursor() noexcept {
    const size_t previousLength = mLineLength;
    for (size_t i = mCursorPosition; i < mLineLength; ++i) {
      mLineBuffer[i] = mLineBuffer[i + 1];
    }
    --mLineLength;

    redrawFromCursor(previousLength);
  }

  void Shell::syncScreenCursor() noexcept {
    const size_t maxColumns = gfx::Console::maxColumns();
    const size_t totalOffset = mInputStartColumn + mCursorPosition;
    const size_t targetColumn = totalOffset % maxColumns;
    const size_t targetRow = mInputStartRow + (totalOffset / maxColumns);
    gfx::Console::setCursor(targetColumn, targetRow);
  }

  void Shell::redrawFromCursor(size_t previousRenderedLength) noexcept {
    const size_t maxColumns = gfx::Console::maxColumns();
    const size_t maxRows = gfx::Console::maxRows();

    // If the command wraps past the bottom row, the console will scroll upward;
    // adjust mInputStartRow so screen coordinates stay aligned with the scrolled text.
    const size_t endOffset = mInputStartColumn + mLineLength;
    const size_t endRow = mInputStartRow + (endOffset / maxColumns);
    if (endRow >= maxRows) {
      const size_t scrollLines = endRow - maxRows + 1;
      mInputStartRow = (mInputStartRow > scrollLines) ? (mInputStartRow - scrollLines) : 0;
    }

    syncScreenCursor();

    for (size_t i = mCursorPosition; i < mLineLength; ++i) {
      gfx::Console::writeChar(mLineBuffer[i]);
    }

    const size_t extraChars = (previousRenderedLength > mLineLength) ? (previousRenderedLength - mLineLength) : 0;
    for (size_t i = 0; i < extraChars; ++i) {
      gfx::Console::writeChar(' ');
    }

    syncScreenCursor();
  }

  void Shell::handleEnter() noexcept {
    gfx::Console::writeChar('\n');
    mLineBuffer[mLineLength] = '\0';

    const char* trimmedCommand = lib::trimLeft(mLineBuffer);
    if (*trimmedCommand != '\0') {
      recordHistory(trimmedCommand);
      executeCommand(trimmedCommand);
    }

    mLineLength = 0;
    mCursorPosition = 0;
    mLineBuffer[0] = '\0';
    mDraftBuffer[0] = '\0';
    mHistoryBrowseOffset = 0;

    printPrompt();
  }

  void Shell::recordHistory(const char* commandLine) noexcept {
    if (mHistoryCount > 0) {
      const size_t lastIndex = (mNextHistorySlot + HISTORY_CAPACITY - 1) % HISTORY_CAPACITY;
      if (lib::stringEquals(mHistory[lastIndex], commandLine)) {
        return;
      }
    }

    lib::copyString(mHistory[mNextHistorySlot], commandLine);

    mNextHistorySlot = (mNextHistorySlot + 1) % HISTORY_CAPACITY;
    if (mHistoryCount < HISTORY_CAPACITY) {
      ++mHistoryCount;
    }
  }

  void Shell::executeCommand(const char* commandLine) noexcept {
    char commandName[MAX_LINE_LENGTH];
    size_t i = 0;
    while (commandLine[i] != '\0' && !lib::isSpace(commandLine[i]) && i + 1 < MAX_LINE_LENGTH) {
      commandName[i] = commandLine[i];
      ++i;
    }
    commandName[i] = '\0';

    if (commandLine[i] != '\0' && !lib::isSpace(commandLine[i])) {
      gfx::Console::write("Error: command name exceeds maximum input buffer length(");
      gfx::Console::writeDec(MAX_LINE_LENGTH - 1);
      gfx::Console::write(" chars).\n");
      return;
    }

    const char* args = lib::trimLeft(commandLine + i);
    const ShellCommand* commands = shellCommands();
    const size_t commandCount = shellCommandCount();

    for (size_t commandIndex = 0; commandIndex < commandCount; ++commandIndex) {
      if (lib::stringEquals(commandName, commands[commandIndex].name)) {
        commands[commandIndex].handler(args);
        return;
      }
    }

    gfx::Console::write("Unknown command: '");
    gfx::Console::write(commandName);
    gfx::Console::write("'. Type 'help' for available commands.\n");
  }

  void Shell::navigateHistoryUp() noexcept {
    if (mHistoryCount == 0 || mHistoryBrowseOffset >= mHistoryCount) {
      return;
    }

    if (mHistoryBrowseOffset == 0) {
      lib::copyString(mDraftBuffer, mLineBuffer);
    }

    ++mHistoryBrowseOffset;

    restoreHistoryEntry();
  }

  void Shell::navigateHistoryDown() noexcept {
    if (mHistoryBrowseOffset == 0) {
      return;
    }

    --mHistoryBrowseOffset;

    if (mHistoryBrowseOffset == 0) {
      replaceInputCommandLine(mDraftBuffer);
      return;
    }

    restoreHistoryEntry();
  }

  void Shell::restoreHistoryEntry() noexcept {
    const size_t index = (mNextHistorySlot + HISTORY_CAPACITY - mHistoryBrowseOffset) % HISTORY_CAPACITY;
    replaceInputCommandLine(mHistory[index]);
  }

  void Shell::replaceInputCommandLine(const char* newCommandLine) noexcept {
    moveCursorToLineStart();
    const size_t previousLength = mLineLength;

    mLineLength = lib::copyString(mLineBuffer, newCommandLine);

    redrawFromCursor(previousLength);
    mCursorPosition = mLineLength;
    syncScreenCursor();
  }

  void Shell::toggleOverwriteMode() noexcept {
    mOverwriteMode = !mOverwriteMode;
    gfx::Console::setCursorStyle(mOverwriteMode ? gfx::Console::CursorStyle::Block
                                                : gfx::Console::CursorStyle::Underline);
  }

  void Shell::handleTabCompletion() noexcept {
    // Only autocomplete when cursor is at the end of the first word (command name)
    for (size_t i = 0; i < mCursorPosition; ++i) {
      if (lib::isSpace(mLineBuffer[i])) {
        return;
      }
    }

    if (mCursorPosition < mLineLength && !lib::isSpace(mLineBuffer[mCursorPosition])) {
      return;
    }

    char prefix[MAX_LINE_LENGTH];
    for (size_t i = 0; i < mCursorPosition; ++i) {
      prefix[i] = mLineBuffer[i];
    }
    prefix[mCursorPosition] = '\0';

    const ShellCommand* commands = shellCommands();
    const size_t commandCount = shellCommandCount();
    size_t matchCount = 0;
    size_t lastMatchIndex = 0;

    for (size_t i = 0; i < commandCount; ++i) {
      if (lib::startsWith(commands[i].name, prefix)) {
        ++matchCount;
        lastMatchIndex = i;
      }
    }

    if (matchCount == 0) {
      return;
    }

    if (matchCount == 1) {
      const char* fullName = commands[lastMatchIndex].name;
      for (size_t i = mCursorPosition; fullName[i] != '\0'; ++i) {
        insertChar(fullName[i]);
      }
      if (mCursorPosition == mLineLength) {
        insertChar(' ');
      }
      return;
    }

    gfx::Console::writeChar('\n');
    for (size_t i = 0; i < commandCount; ++i) {
      if (lib::startsWith(commands[i].name, prefix)) {
        gfx::Console::write(commands[i].name);
        gfx::Console::write("  ");
      }
    }

    gfx::Console::writeChar('\n');
    printPrompt();
    gfx::Console::write(mLineBuffer);
    syncScreenCursor();
  }

}  // namespace kernel
