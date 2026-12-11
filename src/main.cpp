#include <stddef.h>
#include <stdint.h>
#include <limine.h>

#include "arch/x86_64/cpu.hpp"
#include "arch/x86_64/gdt.hpp"
#include "arch/x86_64/pic.hpp"
#include "arch/x86_64/idt.hpp"
#include "arch/x86_64/pit.hpp"
#include "drivers/serial.hpp"
#include "drivers/keyboard.hpp"
#include "gfx/console.hpp"
#include "lib/log.hpp"

namespace {

  [[gnu::used, gnu::section(".limine_requests")]]
  volatile uint64_t limineBaseRevision[] = LIMINE_BASE_REVISION(4);

  [[gnu::used, gnu::section(".limine_requests")]]
  volatile limine_framebuffer_request frameBufferRequest = { .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
                                                             .revision = 0,
                                                             .response = nullptr };

  [[gnu::used, gnu::section(".limine_requests_start")]]
  volatile uint64_t limineRequestsStartMarker[] = LIMINE_REQUESTS_START_MARKER;

  [[gnu::used, gnu::section(".limine_requests_end")]]
  volatile uint64_t limineRequestsEndMarker[] = LIMINE_REQUESTS_END_MARKER;

}  // namespace

extern "C" void kmain() {
  drivers::Serial::initialize();

  if (!LIMINE_BASE_REVISION_SUPPORTED(limineBaseRevision)) {
    lib::Log::error() << "Bootloader does not support Limine base revision 6!";
    arch::cpu::halt();
  }

  if (frameBufferRequest.response == nullptr || frameBufferRequest.response->framebuffer_count < 1 ||
      frameBufferRequest.response->framebuffers == nullptr) {
    lib::Log::error() << "Bootloader did not provide a framebuffer!";
    arch::cpu::halt();
  }

  limine_framebuffer* frameBuffer = frameBufferRequest.response->framebuffers[0];
  if (!gfx::Console::initialize(frameBuffer)) {
    lib::Log::error() << "Unsupported framebuffer format (expected 32 bpp)!";
    arch::cpu::halt();
  }

  lib::Log::info() << "========================================";
  lib::Log::info() << "     GooseOS x86_64 Kernel (v" GOOSE_OS_VERSION ")     ";
  lib::Log::info() << "========================================";

  lib::Log::ok() << "CPU mode: 64-bit Long Mode";
  lib::Log::ok() << "UART 16550 (COM1): 115200 baud, 8N1";
  lib::Log::ok() << "Framebuffer: " << frameBuffer->width << "x" << frameBuffer->height << " (32 bpp) @ "
                 << lib::Hex{ reinterpret_cast<uintptr_t>(frameBuffer->address) };

  arch::cpu::disableInterrupts();

  static arch::GlobalDescriptorTable gdt;
  gdt.initialize();
  lib::Log::ok() << "GDT and TSS initialized";

  arch::pic::initialize();
  lib::Log::ok() << "8259 PIC remapped (IRQ 0..15 -> interrupt vectors 32..47)";

  arch::InterruptDescriptorTable::initialize();
  lib::Log::ok() << "IDT loaded (256 interrupt vectors)";

  arch::ProgrammableIntervalTimer::initialize();
  lib::Log::ok() << "PIT timer initialized (" << arch::ProgrammableIntervalTimer::DEFAULT_FREQUENCY_HZ << " Hz)";

  drivers::Keyboard::initialize();
  lib::Log::ok() << "PS/2 keyboard initialized (IRQ 1)";

  arch::cpu::enableInterrupts();
  lib::Log::ok() << "Core kernel subsystems initialized";

  for (int i = 1; i <= 5; ++i) {
    arch::ProgrammableIntervalTimer::sleepMilliseconds(500);
    lib::Log::info() << "Timer check #" << i << " | ticks = " << arch::ProgrammableIntervalTimer::ticks()
                     << " | uptime = " << arch::ProgrammableIntervalTimer::uptimeMilliseconds() << " ms";
  }

  lib::Log::warning() << "Triggering intentional #BP (int3) to verify Kernel Panic...";
  asm volatile("int3");

  arch::cpu::halt();
}
