#include "kernel/panic.hpp"
#include "arch/x86_64/cpu.hpp"
#include "drivers/serial.hpp"
#include "gfx/console.hpp"
#include "gfx/panic_screen.hpp"

namespace {

  bool sIsPanicking = false;

  template <typename Output>
  void writePanicDetails(const char* message, const arch::InterruptFrame* frame) noexcept {
    Output::write("\r\n\r\n\r\n");
    if (frame != nullptr) {
      Output::write("=== KERNEL PANIC: UNHANDLED CPU EXCEPTION ===");
    } else {
      Output::write("=== KERNEL PANIC: FATAL KERNEL ERROR ===");
    }
    Output::write("\r\n\r\n");
    Output::write(frame != nullptr ? "Exception        : " : "Reason           : ");
    Output::write(message != nullptr ? message : "Unknown error");
    Output::write("\r\n");

    if (frame == nullptr) {
      Output::write("Trigger          : Software / Kernel Assertion");

      Output::write("\r\n\r\n");
      Output::write("==============================================");
      Output::write("\r\n\r\n\r\n\r\n");
      return;
    }

    Output::write("Interrupt vector : ");
    Output::writeDec(frame->interruptVectorNumber);
    Output::write("\r\n");

    Output::write("Error Code       : ");
    Output::writeHex(frame->errorCode);
    Output::write("\r\n");

    Output::write("==============================================");
    Output::write("\r\n");

    Output::write("RIP              : ");
    Output::writeHex(frame->rip);
    Output::write(" | CS : ");
    Output::writeHex(frame->cs);
    Output::write("\r\n");

    Output::write("RSP              : ");
    Output::writeHex(frame->rsp);
    Output::write(" | SS : ");
    Output::writeHex(frame->ss);
    Output::write("\r\n");

    Output::write("RFLAGS           : ");
    Output::writeHex(frame->rflags);
    Output::write("\r\n");

    Output::write("==============================================");
    Output::write("\r\n");

    Output::write("RAX              : ");
    Output::writeHex(frame->rax);
    Output::write(" | R9  : ");
    Output::writeHex(frame->r9);
    Output::write("\r\n");

    Output::write("RBX              : ");
    Output::writeHex(frame->rbx);
    Output::write(" | R10 : ");
    Output::writeHex(frame->r10);
    Output::write("\r\n");

    Output::write("RCX              : ");
    Output::writeHex(frame->rcx);
    Output::write(" | R11 : ");
    Output::writeHex(frame->r11);
    Output::write("\r\n");

    Output::write("RDX              : ");
    Output::writeHex(frame->rdx);
    Output::write(" | R12 : ");
    Output::writeHex(frame->r12);
    Output::write("\r\n");

    Output::write("RSI              : ");
    Output::writeHex(frame->rsi);
    Output::write(" | R13 : ");
    Output::writeHex(frame->r13);
    Output::write("\r\n");

    Output::write("RDI              : ");
    Output::writeHex(frame->rdi);
    Output::write(" | R14 : ");
    Output::writeHex(frame->r14);
    Output::write("\r\n");

    Output::write("RBP              : ");
    Output::writeHex(frame->rbp);
    Output::write(" | R15 : ");
    Output::writeHex(frame->r15);
    Output::write("\r\n");

    Output::write("R8               : ");
    Output::writeHex(frame->r8);
    Output::write("\r\n");

    Output::write("\r\n");
    Output::write("==============================================");
    Output::write("\r\n\r\n\r\n\r\n");
  }

  [[noreturn]] void executePanic(const char* message, const arch::InterruptFrame* frame) noexcept {
    arch::cpu::disableInterrupts();

    // Prevent recursive triple fault if an exception occurs during panic handling
    if (sIsPanicking) {
      arch::cpu::halt();
    }
    sIsPanicking = true;

    if (drivers::Serial::isReady()) {
      writePanicDetails<drivers::Serial>(message, frame);
    }

    if (!gfx::Console::isReady()) {
      arch::cpu::halt();
    }

    gfx::Console::setCursorVisible(false);

    if (gfx::PanicScreen::canRender()) {
      gfx::PanicScreen::render(message, frame);
      arch::cpu::halt();
    }

    gfx::Console::setColors(gfx::PanicScreen::FG_WHITE, gfx::PanicScreen::BG_DARK_RED);
    gfx::Console::clear();
    writePanicDetails<gfx::Console>(message, frame);

    arch::cpu::halt();
  }

}  // namespace

namespace kernel {

  void panic(const char* message, const arch::InterruptFrame& frame) noexcept {
    executePanic(message, &frame);
  }

  void panic(const char* message) noexcept {
    executePanic(message, nullptr);
  }

}  // namespace kernel
