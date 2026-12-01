#include "arch/x86_64/idt.hpp"
#include "arch/x86_64/descriptor_table.hpp"
#include "arch/x86_64/gdt.hpp"
#include "arch/x86_64/cpu.hpp"
#include "lib/log.hpp"

extern "C" const uint64_t isrStubTable[arch::InterruptDescriptorTable::INTERRUPT_COUNT];

extern "C" void dispatchInterrupt(arch::InterruptFrame* frame) noexcept {
  if (frame != nullptr) {
    arch::InterruptDescriptorTable::handleInterrupt(*frame);
  }
}

namespace {

  constexpr uint8_t GATE_INTERRUPT = 0x8E;  // Present = 1, DPL = 0 (Ring 0), 64-bit Interrupt Gate
  constexpr uint8_t DOUBLE_FAULT_VECTOR = 8;
  constexpr uint8_t DOUBLE_FAULT_IST_INDEX = 1;  // Matches mTaskStateSegment.ist1 in GDT
  constexpr uint8_t EXCEPTION_COUNT = 32;

  constexpr const char* EXCEPTION_NAMES[EXCEPTION_COUNT] = {
    "Divide-by-Zero Error (#DE)",
    "Debug (#DB)",
    "Non-Maskable Interrupt (NMI)",
    "Breakpoint (#BP)",
    "Overflow (#OF)",
    "Bound Range Exceeded (#BR)",
    "Invalid Opcode (#UD)",
    "Device Not Available (#NM)",
    "Double Fault (#DF)",
    "Coprocessor Segment Overrun",
    "Invalid TSS (#TS)",
    "Segment Not Present (#NP)",
    "Stack-Segment Fault (#SS)",
    "General Protection Fault (#GP)",
    "Page Fault (#PF)",
    "Reserved Exception (15)",
    "x87 Floating-Point Exception (#MF)",
    "Alignment Check (#AC)",
    "Machine Check (#MC)",
    "SIMD Floating-Point Exception (#XM)",
    "Virtualization Exception (#VE)",
    "Control Protection Exception (#CP)",
    "Reserved Exception (22)",
    "Reserved Exception (23)",
    "Reserved Exception (24)",
    "Reserved Exception (25)",
    "Reserved Exception (26)",
    "Reserved Exception (27)",
    "Hypervisor Injection Exception (#HV)",
    "VMM Communication Exception (#VC)",
    "Security Exception (#SX)",
    "Reserved Exception (31)",
  };

  [[noreturn]] void handleUnhandledException(const arch::InterruptFrame& frame) noexcept {
    arch::cpu::disableInterrupts();

    const char* name = (frame.interruptVectorNumber < EXCEPTION_COUNT) ? EXCEPTION_NAMES[frame.interruptVectorNumber]
                                                                       : "Unknown CPU Exception";

    lib::Log::error() << "";
    lib::Log::error() << "";
    lib::Log::error() << "";
    lib::Log::error() << "=== KERNEL PANIC: UNHANDLED CPU EXCEPTION ===";
    lib::Log::error() << "";
    lib::Log::error() << "Exception        : " << name;
    lib::Log::error() << "Interrupt vector : " << frame.interruptVectorNumber;
    lib::Log::error() << "Error Code       : " << lib::Hex{ frame.errorCode };
    lib::Log::error() << "RIP              : " << lib::Hex{ frame.rip } << " | CS : " << lib::Hex{ frame.cs };
    lib::Log::error() << "RSP              : " << lib::Hex{ frame.rsp } << " | SS : " << lib::Hex{ frame.ss };
    lib::Log::error() << "RFLAGS           : " << lib::Hex{ frame.rflags };
    lib::Log::error() << "RAX              : " << lib::Hex{ frame.rax } << " | RBX : " << lib::Hex{ frame.rbx }
                      << " | RCX : " << lib::Hex{ frame.rcx };
    lib::Log::error() << "RDX              : " << lib::Hex{ frame.rdx } << " | RSI : " << lib::Hex{ frame.rsi }
                      << " | RDI : " << lib::Hex{ frame.rdi };
    lib::Log::error() << "RBP              : " << lib::Hex{ frame.rbp } << " | R8  : " << lib::Hex{ frame.r8 }
                      << " | R9  : " << lib::Hex{ frame.r9 };
    lib::Log::error() << "R10              : " << lib::Hex{ frame.r10 } << " | R11 : " << lib::Hex{ frame.r11 }
                      << " | R12 : " << lib::Hex{ frame.r12 };
    lib::Log::error() << "R13              : " << lib::Hex{ frame.r13 } << " | R14 : " << lib::Hex{ frame.r14 }
                      << " | R15 : " << lib::Hex{ frame.r15 };
    lib::Log::error() << "";
    lib::Log::error() << "=============================================";
    lib::Log::error() << "";
    lib::Log::error() << "";
    lib::Log::error() << "";

    arch::cpu::halt();
  }

}  // namespace

namespace arch {

  void InterruptDescriptorTable::initialize() noexcept {
    static_assert(sizeof(GateDescriptor) == 16);

    for (size_t interruptVector = 0; interruptVector < INTERRUPT_COUNT; ++interruptVector) {
      const uint8_t istIndex = (interruptVector == DOUBLE_FAULT_VECTOR) ? DOUBLE_FAULT_IST_INDEX : 0;
      mEntries[interruptVector] = makeGate(isrStubTable[interruptVector], GATE_INTERRUPT, istIndex);
      mHandlers[interruptVector] = nullptr;
    }

    const DescriptorTablePointer idtr{
      .limit = static_cast<uint16_t>(sizeof(mEntries) - 1),
      .base = reinterpret_cast<uint64_t>(mEntries),
    };

    asm volatile("lidt %0" : : "m"(idtr) : "memory");
  }

  void InterruptDescriptorTable::registerHandler(uint8_t interruptVector, InterruptHandler handler) noexcept {
    mHandlers[interruptVector] = handler;
  }

  void InterruptDescriptorTable::unregisterHandler(uint8_t interruptVector) noexcept {
    mHandlers[interruptVector] = nullptr;
  }

  void InterruptDescriptorTable::handleInterrupt(InterruptFrame& frame) noexcept {
    if (frame.interruptVectorNumber < INTERRUPT_COUNT) {
      const InterruptHandler handler = mHandlers[frame.interruptVectorNumber];
      if (handler != nullptr) {
        handler(frame);
        return;
      }
    }

    if (frame.interruptVectorNumber < EXCEPTION_COUNT) {
      handleUnhandledException(frame);
    }
  }

  InterruptDescriptorTable::GateDescriptor InterruptDescriptorTable::makeGate(uint64_t handlerAddress,
                                                                              uint8_t typeAttributes,
                                                                              uint8_t istIndex) noexcept {
    return GateDescriptor{
      .offsetLow = static_cast<uint16_t>(handlerAddress & 0xFFFF),
      .segmentSelector = toUInt16(SegmentSelector::KernelCode),
      .ist = static_cast<uint8_t>(istIndex & 0x07),
      .typeAttributes = typeAttributes,
      .offsetMiddle = static_cast<uint16_t>((handlerAddress >> 16) & 0xFFFF),
      .offsetHigh = static_cast<uint32_t>((handlerAddress >> 32) & 0xFFFFFFFF),
      .reserved = 0,
    };
  }

}  // namespace arch
