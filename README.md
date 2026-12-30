# GooseOS

<a href="https://github.com/UshakovSergeySergey/goose-os/actions/workflows/build.yml?query=branch%3Amain">
  <img src="https://img.shields.io/github/actions/workflow/status/UshakovSergeySergey/goose-os/build.yml?branch=main&label=Build%20GooseOS&logo=github" alt="Build GooseOS" width="310">
</a>

*Читать на русском: [README.ru.md](README.ru.md) · Project Roadmap: [ROADMAP.md](docs/ROADMAP.md) · Development Blog (RU): [Triple Fault](https://t.me/+nXGP9_HFbawxZDEy)*

![GooseOS Preview](docs/preview.webp)

An educational 64-bit `x86_64` operating system kernel written from scratch in freestanding C++20 using the **Limine** boot protocol (`v12.11.1`, base revision `6`).

> **Note:** Since `GooseOS v0.4.0`, the Limine base revision in `src/main.cpp` is temporarily set to `4` so legacy `8259 PIC`, `PIT`, and `PS/2` interrupts pass through to the CPU. Once virtual memory management (`VMM`) and `Local APIC` / `IOAPIC` drivers are implemented, the kernel will switch to `APIC` and restore base revision `6`.

## Project Goal

The ultimate goal of GooseOS is to run Quake III Arena with sound and LAN multiplayer on two physical computers running GooseOS.

Quake and Quake II are intermediate milestones.

See the [project roadmap](docs/ROADMAP.md) for more details.

## Project Structure

* `src/main.cpp` — kernel entry point (`kmain`), core subsystem initialization (`GDT`, `PIC`, `IDT`, `PIT`, `PS/2 Keyboard`), and interactive shell launch.
* `src/arch/x86_64/cpu.hpp` / `cpu.cpp` — low-level CPU control primitives (`cli`, `sti`, `hlt`, `pause`), system reboot cascade, and `CPUID` processor query (`queryInfo`).
* `src/arch/x86_64/port.hpp` — type-safe x86 I/O port access (`read<T>`, `write<T>`, `wait`).
* `src/arch/x86_64/descriptor_table.hpp` — pointer wrapper (size and base address) used to load the `GDT` and `IDT` into the CPU's `GDTR` and `IDTR` registers.
* `src/arch/x86_64/gdt.hpp` / `gdt.cpp` / `gdt.S` — Global Descriptor Table (`GDT` with code and data segments for `Ring 0` and `Ring 3` privilege levels) and Task State Segment (`TSS`) with a dedicated `IST1` for `Double Fault`.
* `src/arch/x86_64/pic.hpp` / `pic.cpp` — `Intel 8259 PIC` interrupt controller driver remapping hardware `IRQ 0..15` to `IDT 32..47` interrupt vectors.
* `src/arch/x86_64/idt.hpp` / `idt.cpp` / `isr.S` — 256-vector Interrupt Descriptor Table (`IDT`), assembly `ISR` stubs (`isrStub0..255`), and interrupt/exception dispatching.
* `src/arch/x86_64/pit.hpp` / `pit.cpp` — Intel `8253/8254 PIT` system timer driver (`1000 Hz`); tracks system uptime and suspends execution for a given number of milliseconds (`sleepMilliseconds`).
* `src/arch/x86_64/linker.ld` — Higher Half Kernel (`0xffffffff80000000`) linker script with 4 KB page alignment.
* `src/drivers/serial.hpp` / `serial.cpp` — UART 16550 (`COM1`) serial port driver for early kernel logging and panic diagnostics.
* `src/drivers/key_event.hpp` — keyboard event, key code, and modifier key definitions.
* `src/drivers/keyboard.hpp` / `keyboard.cpp` — `8042 PS/2` keyboard driver (`IRQ 1`) with Scan Code Set 1 decoding, `Shift`/`CapsLock` state tracking, and an interrupt-safe event ring buffer.
* `src/gfx/font8x16.hpp` — 8x16 IBM VGA bitmap font table for framebuffer text rendering.
* `src/gfx/console.hpp` / `console.cpp` — 32-bit XRGB linear framebuffer text console with scrolling, color support, and software XOR cursor (`Underline` / `Block`).
* `src/gfx/panic_screen.hpp` / `panic_screen.cpp` — graphical Kernel Panic screen with a full CPU register dump and mascot ASCII art.
* `src/kernel/panic.hpp` / `panic.cpp` — fatal kernel error and unhandled CPU exception handler with recursive triple-fault protection and serial/screen output.
* `src/kernel/shell.hpp` / `shell.cpp` — interactive kernel shell (`goose> `) with line editing, multi-line wrapping, Tab completion, `Ctrl+L`/`Ctrl+C` shortcuts, and command history with input draft preservation.
* `src/kernel/random.hpp` / `random.cpp` — fast `Xorshift32` pseudo-random number generator (`seedRandom`, `nextRandom`, `randomRange`) for kernel subsystems.
* `src/kernel/shell_commands.hpp` / `shell_commands.cpp` — built-in shell commands (`help`, `clear`, `version`, `uptime`, `echo`, `honk`, `panic`, `reboot`, `shutdown`, `cpuid`, `newyear`).
* `src/kernel/new_year/scene.hpp` / `scene.cpp` — procedural pixel-art winter scene generator and dirty-cell delta renderer.
* `src/kernel/new_year/demo.hpp` / `demo.cpp` — interactive New Year pixel-art demo (`newyear`) with snowfall, wind drift, and fireworks.
* `src/lib/char.hpp` — ASCII character classification helpers (`isSpace`, `isAlpha`, `isDigit`, `isWordChar`, `isPrintable`).
* `src/lib/ring_buffer.hpp` — fixed-capacity lock-free single-producer/single-consumer ring buffer template.
* `src/lib/string.hpp` — freestanding string comparison, prefix matching, trimming, and bounded copy utilities.
* `src/lib/text_output.hpp` — CRTP static polymorphism helper for string, decimal, and hexadecimal formatting.
* `src/lib/log.hpp` / `log.cpp` — RAII stream logger (`Log::info()`, `ok()`, `warning()`, `error()`) mirroring output to both Serial and Console.
* `src/lib/traits.hpp` — freestanding C++20 type traits and concepts.
* `.github/workflows/build.yml` — GitHub Actions CI workflow for building `.iso` artifacts and publishing releases.
* `assets/bootloader_wallpaper.jpg` — custom mascot wallpaper for the Limine boot menu.
* `limine.conf` — Limine bootloader configuration and theme settings.
* `scripts/setup.sh` — downloads and builds the Limine bootloader SDK into `third-party/limine`.
* `scripts/make-bootable-usb.sh` — flashes the hybrid ISO image onto a USB drive.
* `CMakeLists.txt` — `x86_64-elf` cross-compilation and hybrid ISO packaging setup.

## Prerequisites (Ubuntu / Debian)

Install the required toolchain, ISO builder, and emulator:

```bash
sudo apt update && sudo apt install -y clang lld cmake xorriso qemu-system-x86 curl tar make gcc
```

## Building and Running

1. **Download and build the Limine bootloader SDK** (run once after cloning):
   ```bash
   ./scripts/setup.sh
   ```

2. **Configure the CMake build** (run once or after modifying `CMakeLists.txt`):
   ```bash
   cmake -B build
   ```

3. **Build the ISO image and run in QEMU** (serial logs are routed to `stdio`):
   ```bash
   cmake --build build --target run
   ```

## CMake Targets

| Command | Description |
| :--- | :--- |
| `cmake --build build` | Default target (`all`): compiles the kernel and builds `build/goose-os.iso`. |
| `cmake --build build --target kernel.elf` | Compiles and links only the kernel ELF binary (`build/kernel.elf`). |
| `cmake --build build --target iso` | Builds the hybrid BIOS/UEFI bootable image (`build/goose-os.iso`). |
| `cmake --build build --target run` | Builds the latest ISO image and launches it in QEMU with serial output. |
| `cmake --build build --target clean` | Removes compiled object files and the kernel binary. |

## Flashing to a USB Drive

To create a bootable USB drive (raw `dd` mode supporting both BIOS and UEFI):

1. Identify your USB drive device name (e.g., `/dev/sdb`):
   ```bash
   lsblk -o NAME,SIZE,MODEL,TRAN
   ```

2. Flash the built ISO image using the helper script (**all data on the target drive will be erased**):
   ```bash
   sudo ./scripts/make-bootable-usb.sh build/goose-os.iso /dev/sdX
   ```

> **Note:** To boot on real hardware, disable **Secure Boot** in your UEFI firmware settings.

## Contributing

GooseOS is a personal educational and engineering project. At this stage, external pull requests are not accepted.

Feedback, technical discussions, bug reports, and suggestions are welcome.
