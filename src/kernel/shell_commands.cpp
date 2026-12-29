#include "kernel/shell_commands.hpp"
#include "kernel/new_year/demo.hpp"
#include "gfx/console.hpp"
#include "arch/x86_64/pit.hpp"
#include "arch/x86_64/cpu.hpp"
#include "lib/string.hpp"

namespace {

  void writeZeroPadded(uint64_t value, size_t minWidth) noexcept {
    size_t digits = 1;
    uint64_t temp = value;
    while (temp >= 10) {
      temp /= 10;
      ++digits;
    }

    for (size_t i = digits; i < minWidth; ++i) {
      gfx::Console::writeChar('0');
    }
    gfx::Console::writeDec(value);
  }

  void cmdHelp(const char* args) noexcept;

  void cmdClear(const char*) noexcept {
    gfx::Console::clear();
  }

  void cmdVersion(const char*) noexcept {
    gfx::Console::write("GooseOS x86_64 Kernel v");
    gfx::Console::write(GOOSE_OS_VERSION);
    gfx::Console::write(" (built with ");
    gfx::Console::write(__VERSION__);
    gfx::Console::write(")\n");
  }

  void cmdUptime(const char*) noexcept {
    const uint64_t ticks = arch::ProgrammableIntervalTimer::ticks();
    const uint64_t totalMilliseconds = arch::ProgrammableIntervalTimer::uptimeMilliseconds();
    const uint64_t totalSeconds = totalMilliseconds / 1000;
    const uint64_t hours = totalSeconds / 3600;
    const uint64_t minutes = (totalSeconds % 3600) / 60;
    const uint64_t seconds = totalSeconds % 60;
    const uint64_t milliseconds = totalMilliseconds % 1000;

    gfx::Console::write("Uptime: ");
    gfx::Console::writeDec(hours);
    gfx::Console::write("h ");
    writeZeroPadded(minutes, 2);
    gfx::Console::write("m ");
    writeZeroPadded(seconds, 2);
    gfx::Console::write(".");
    writeZeroPadded(milliseconds, 3);
    gfx::Console::write("s (");
    gfx::Console::writeDec(ticks);
    gfx::Console::write(" PIT ticks)\n");
  }

  void cmdEcho(const char* args) noexcept {
    const char* text = lib::trimLeft(args);
    gfx::Console::write(text);
    gfx::Console::writeChar('\n');
  }

  void cmdHonk(const char*) noexcept {
    gfx::Console::write(R"(
                                   .--------------------------.
                                 /                              \
                                |     HONK! GooseOS is alive!    |
                                 \                              /
                                  '----.  .--------------------'
                                       | /
                        #######        |/
                       ##########
                      #############
                     #########   ####
                     ######
                     ######
                      ######
                      #######
                       #######
                       ########
                     ###########
            ####################
         #######################
    #############################
################################
###################################
 #################################
       #########################
        ######################
         #################
               #####    ###
                 ######  #####
)");
  }

  void cmdPanic(const char*) noexcept {
    // Trigger an intentional #BP (Breakpoint) CPU exception to test the Kernel Panic screen
    asm volatile("int3");
  }

  void cmdReboot(const char*) noexcept {
    arch::cpu::reboot();
  }

  void cmdShutdown(const char*) noexcept {
    gfx::Console::setCursorVisible(false);
    gfx::Console::write("System halted. It is now safe to turn off your computer. \n");
    arch::cpu::halt();
  }

  void cmdCpuId(const char*) noexcept {
    const arch::cpu::CpuInfo cpuInfo = arch::cpu::queryInfo();

    gfx::Console::write("Vendor   : ");
    gfx::Console::write(cpuInfo.vendor);
    gfx::Console::writeChar('\n');

    gfx::Console::write("Model    : ");
    gfx::Console::write(cpuInfo.model);
    gfx::Console::writeChar('\n');

    gfx::Console::write("Features :");
    // clang-format off
    if (cpuInfo.features.apic)        gfx::Console::write(" APIC");
    if (cpuInfo.features.mmx)         gfx::Console::write(" MMX");
    if (cpuInfo.features.sse)         gfx::Console::write(" SSE");
    if (cpuInfo.features.sse2)        gfx::Console::write(" SSE2");
    if (cpuInfo.features.sse3)        gfx::Console::write(" SSE3");
    if (cpuInfo.features.ssse3)       gfx::Console::write(" SSSE3");
    if (cpuInfo.features.sse41)       gfx::Console::write(" SSE4.1");
    if (cpuInfo.features.sse42)       gfx::Console::write(" SSE4.2");
    if (cpuInfo.features.avx)         gfx::Console::write(" AVX");
    if (cpuInfo.features.hypervisor)  gfx::Console::write(" HYPERVISOR");
    // clang-format on
    gfx::Console::writeChar('\n');
  }

  void cmdNewYear(const char*) noexcept {
    kernel::new_year::runDemo();
  }

  constexpr kernel::ShellCommand COMMANDS[] = {
    // clang-format off
    { .name = "help",       .usage = "help",        .description = "List all available shell commands",                   .handler = cmdHelp      },
    { .name = "clear",      .usage = "clear",       .description = "Clear the console screen",                            .handler = cmdClear     },
    { .name = "version",    .usage = "version",     .description = "Display GooseOS kernel version and build info",       .handler = cmdVersion   },
    { .name = "uptime",     .usage = "uptime",      .description = "Show system uptime and PIT timer ticks",              .handler = cmdUptime    },
    { .name = "echo",       .usage = "echo [text]", .description = "Print arguments back to the console",                 .handler = cmdEcho      },
    { .name = "honk",       .usage = "honk",        .description = "Summon the kernel goose",                             .handler = cmdHonk      },
    { .name = "panic",      .usage = "panic",       .description = "Trigger an intentional CPU breakpoint exception",     .handler = cmdPanic     },
    { .name = "reboot",     .usage = "reboot",      .description = "Restart the system",                                  .handler = cmdReboot    },
    { .name = "shutdown",   .usage = "shutdown",    .description = "Halt the CPU for safe power-off",                     .handler = cmdShutdown  },
    { .name = "cpuid",      .usage = "cpuid",       .description = "Display CPU vendor, model name and features",         .handler = cmdCpuId     },
    { .name = "newyear",    .usage = "newyear",     .description = "Launch the New Year pixel snow and fireworks scene",  .handler = cmdNewYear   },
    // clang-format on
  };

  constexpr size_t COMMAND_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);

  void cmdHelp(const char*) noexcept {
    gfx::Console::write("Available commands:\n");
    for (size_t i = 0; i < COMMAND_COUNT; ++i) {
      gfx::Console::write("  ");
      gfx::Console::write(COMMANDS[i].usage);

      const size_t usageLength = lib::stringLength(COMMANDS[i].usage);
      const size_t pad = (usageLength < 16) ? (16 - usageLength) : 2;
      for (size_t p = 0; p < pad; ++p) {
        gfx::Console::writeChar(' ');
      }

      gfx::Console::write("- ");
      gfx::Console::write(COMMANDS[i].description);
      gfx::Console::writeChar('\n');
    }
  }

}  // namespace

namespace kernel {

  const ShellCommand* shellCommands() noexcept {
    return COMMANDS;
  }

  size_t shellCommandCount() noexcept {
    return COMMAND_COUNT;
  }

}  // namespace kernel
