# GooseOS Roadmap

*Читать на русском: [ROADMAP.ru.md](ROADMAP.ru.md) · Back to overview: [README.md](../README.md)*

The primary goal of GooseOS is to build a full-featured 64-bit (`x86_64`) operating system kernel from scratch in freestanding C++20 capable of running **Quake III Arena** (with sound and LAN multiplayer), using **Quake I** and **Quake II** (software CPU renderer) as intermediate integration milestones.

---

## Development Milestones

* [🟢] **Milestone 1 (`v0.1.0`) — Basic Kernel Boot (`Limine`) and `64-bit Long Mode`**
  * **Goal:** build a minimal freestanding `x86_64` kernel, boot it via Limine, and verify that the system starts in QEMU and on real hardware.
  * **Tasks:** cross-compilation setup (`clang++`, `ld.lld`, `CMake`), Higher Half Kernel linker script (`0xffffffff80000000`), Limine protocol requests (base revision and linear framebuffer), initial graphical screen output test, and hybrid ISO image packaging (`BIOS` + `UEFI`).

* [🟢] **Milestone 2 (`v0.2.0`) — Kernel Architecture, I/O Ports, and `Serial` (`UART 16550`)**
  * **Goal:** establish a modular kernel layout and set up a reliable debug output channel to the host terminal.
  * **Tasks:** splitting source code into layers (`arch/x86_64`, `drivers`, `lib`), low-level CPU control primitives (`cli`, `sti`, `hlt`, `pause`), type-safe x86 I/O port access (`inb`/`outb`), `UART 16550 (COM1)` serial port driver, and a USB drive flashing script.

* [🟢] **Milestone 3 (`v0.3.0`) — Framebuffer Text Console and Stream Logger**
  * **Goal:** enable readable colored text output directly on screen and unify the logging subsystem.
  * **Tasks:** IBM VGA `8x16` bitmap font, 32-bit text console (`XRGB`) over the linear framebuffer with color support and scrolling, CRTP text formatter, and RAII stream logger (`Log::info()`, `ok()`, `warning()`, `error()`) mirroring messages to both `COM1` and the screen.

* [🟢] **Milestone 4 (`v0.4.0`) — Descriptor Tables, Hardware Interrupts, and System Timer**
  * **Goal:** take control of CPU memory protection, hardware interrupts, system timekeeping, and critical CPU exceptions.
  * **Tasks:** Global Descriptor Table (`GDT` for `Ring 0`/`Ring 3`) and `TSS` with an `IST1` stack for Double Faults, `8259 PIC` remapping (`IRQ 0..15` -> vectors `32..47`), 256-vector `IDT` with assembly `ISR` stubs, `8253/8254 PIT` system timer (`1000 Hz`), and Kernel Panic screen with a full register dump.

* [🟢] **Milestone 5 (`v0.5.0`) — Keyboard (`PS/2`) + Interactive `Kernel Shell`**
  * **Goal:** add text input to the OS and allow controlling the system from the console.
  * **Tasks:** `8042 PS/2` controller and keyboard driver (`IRQ 1`, scancode decoding, `Shift`/`CapsLock`, ring buffer of key press/release events) + command `Shell` with the `goose> ` prompt, line editing, and initial built-in utilities (`help`, `clear`, `uptime`, `echo`, `cpuid`, `reboot`, `panic`).

* [🔴] **Milestone 6 (`v0.6.0`) — Mouse (`PS/2`) + Graphical Cursor over Console**
  * **Goal:** add the second primary input device for 3D camera look and render a cursor over the text screen without corrupting underlying text.
  * **Tasks:** auxiliary `PS/2` channel initialization (`IRQ 12`), decoding 3-byte (and 4-byte scroll wheel) movement/button packets + rendering a cursor sprite into the framebuffer while saving and restoring background pixels on movement.

* [🔴] **Milestone 7 (`v0.7.0`) — Physical and Virtual Memory Management (`PMM` and `VMM`)**
  * **Goal:** track all system RAM and manage CPU page tables.
  * **Tasks:** reading the Limine memory map (`memmap` and `HHDM`), Physical Memory Manager (`PMM` — `4 KiB` page frame bitmap), Virtual Memory Manager (`VMM` — 4-level `PML4` page tables with MMIO mapping support), and the `meminfo` utility in `Shell`.

* [🔴] **Milestone 8 (`v0.8.0`) — Kernel Heap (`kmalloc`), Full C++, and Switch to `APIC`**
  * **Goal:** enable dynamic memory allocation in the kernel and migrate the interrupt subsystem to modern `x86_64` hardware.
  * **Tasks:** kernel heap allocator (`kmalloc` / `kfree`), global `new` / `delete` operators (enabling polymorphism, smart pointers, and dynamic containers `lib::Vector` / `lib::String`), `Local APIC Timer` + `IOAPIC` drivers, and restoring the Limine protocol base revision to `6`.

* [🔴] **Milestone 9 (`v0.9.0`) — Storage Devices and Virtual File System (`VFS`)**
  * **Goal:** enable reading and writing files (resource archives `.pak` / `.pk3`, configs, and savegames).
  * **Tasks:** `PCI` bus scanning, storage controller driver (`AHCI` / `IDE ATA`), Virtual File System abstraction layer (`VFS`: `open`, `read`, `write`, `seek`, `readdir`), `initrd` and `FAT32` filesystem support, plus `ls`, `cat`, `cd`, and `pwd` commands in `Shell`.

* [🔴] **Milestone 10 (`v0.10.0`) — Multicore (`SMP`), Thread Scheduler, and `FPU/SSE2`**
  * **Goal:** bring up all CPU cores, enable `SSE2` vector instructions, and implement preemptive multitasking.
  * **Tasks:** `ACPI MADT` table parsing (discovering all CPU cores), waking up secondary cores (`INIT-SIPI-SIPI`), preemptive thread scheduler (driven by `APIC` timer interrupts), enabling `x87 FPU` / `SSE` / `SSE2` in `CR0`/`CR4` with context saving (`fxsave`/`fxrstor`), and synchronization primitives (`Spinlock`, `Mutex`).

* [🔴] **Milestone 11 (`v0.11.0`) — User Mode (`Ring 3`), `ELF`, `mmap`, and Syscalls**
  * **Goal:** isolate user programs from the kernel and run compiled executables as separate multithreaded processes.
  * **Tasks:** per-process virtual address spaces (`PML4`), `ELF64` binary loader, switching to unprivileged `Ring 3` mode (using `GDT` descriptors and the `TSS` `rsp0` stack), system call interface (`syscall` / `sysret`), process memory management (`mmap` / `munmap`), user thread creation (`clone`), and `futex`.

* [🔴] **Milestone 12 (`v0.12.0`) — Porting `libc` and Milestone Test: Running `Quake I` and `Quake II` (CPU Renderer)**
  * **Goal:** verify filesystem, input, timers, and framebuffer subsystems on real 3D engines with software rendering before moving to OpenGL.
  * **Tasks:** porting the C standard library (`mlibc` or `newlib`: `malloc`/`free`, `fopen`/`fread`, `printf`, `pthread`, timers), syscalls for forwarding keyboard/mouse events and blitting frames to the framebuffer, building and running `Quake I` (`TyrQuake`) and statically linked `Quake II` (`Yamagi Quake II` / `ref_soft`).

* [🔴] **Milestone 13 (`v0.13.0`) — Software OpenGL (`Mesa3D` / `OSMesa`), `zlib`, and Running `Quake III Arena`**
  * **Goal:** bring up a software 3D OpenGL pipeline on a multicore CPU and run the main target — `Quake III Arena`.
  * **Tasks:** building `zlib` (for reading `.pk3` archives) and software OpenGL (`Mesa OSMesa` / `softpipe` with multithreaded `SSE2` rasterization), adapting the `ioquake3` system backend (video, relative mouse look, timers), and running maps from `baseq3/pak0.pk3` in 32-bit color.

* [🔴] **Milestone 14 (`v0.14.0`) — Audio Subsystem (`Intel AC'97` / `Intel HDA`)**
  * **Goal:** bring all three Quake games to life with gunshots, footsteps, announcer voice lines, and soundtrack.
  * **Tasks:** sound card `PCI` driver (`Intel AC'97` or `Intel HDA`), DMA ring buffer for streaming PCM audio output, audio playback syscalls, and connecting the `ioquake3` audio backend.

* [🔴] **Milestone 15 (`v1.0.0` — Bonus) — Network Stack and `Quake III` LAN Multiplayer**
  * **Goal:** connect two machines (or two QEMU instances) over a local network for LAN Deathmatch.
  * **Tasks:** network card `PCI` driver (`Intel e1000` or `RTL8139`), basic network stack (`Ethernet`, `ARP`, `IPv4`, `UDP`), non-blocking sockets (`socket`, `bind`, `sendto`, `recvfrom`), and LAN multiplayer in `ioquake3`.

---

## Future Ideas (If We Get Bored)

* Disk OS installer
* Window manager
* Porting to other targets (`embedded`, `IoT`, `32-bit`, or `ARM` / `RISC-V` architectures)
* Multi-user support like a real OS (username/password, `root` user, permission groups)

---

## Technical Debt (TODO)

* Implement `APIC` drivers and restore the Limine protocol base revision to `6`
* Add a circular scrollback buffer to `gfx::Console` so very long commands exceeding screen height do not lose top lines permanently on `scrollUp()` and can be scrolled back
