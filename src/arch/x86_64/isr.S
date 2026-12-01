.section .text
.code64

.extern dispatchInterrupt

.macro ISR_NO_ERROR interruptVector
.global isrStub\interruptVector
isrStub\interruptVector:
    pushq $0                // Dummy error code to keep InterruptFrame uniform
    pushq $\interruptVector // Interrupt vector number
    jmp isrCommonStub
.endm

.macro ISR_WITH_ERROR interruptVector
.global isrStub\interruptVector
isrStub\interruptVector:
    // CPU already pushed the 64-bit error code
    pushq $\interruptVector // Interrupt vector number
    jmp isrCommonStub
.endm

// Helper macro so Clang's integrated assembler can concatenate the interrupt vector index into symbol names
.macro ISR_STUB_ENTRY interruptVector
    .quad isrStub\interruptVector
.endm

// CPU Exceptions (0..31)
ISR_NO_ERROR    0           // #DE Divide Error
ISR_NO_ERROR    1           // #DB Debug
ISR_NO_ERROR    2           // NMI Non-Maskable Interrupt
ISR_NO_ERROR    3           // #BP Breakpoint
ISR_NO_ERROR    4           // #OF Overflow
ISR_NO_ERROR    5           // #BR Bound Range Exceeded
ISR_NO_ERROR    6           // #UD Invalid Opcode
ISR_NO_ERROR    7           // #NM Device Not Available
ISR_WITH_ERROR  8           // #DF Double Fault (uses IST1)
ISR_NO_ERROR    9           // Coprocessor Segment Overrun (reserved)
ISR_WITH_ERROR  10          // #TS Invalid TSS
ISR_WITH_ERROR  11          // #NP Segment Not Present
ISR_WITH_ERROR  12          // #SS Stack-Segment Fault
ISR_WITH_ERROR  13          // #GP General Protection Fault
ISR_WITH_ERROR  14          // #PF Page Fault
ISR_NO_ERROR    15          // Reserved
ISR_NO_ERROR    16          // #MF x87 Floating-Point Exception
ISR_WITH_ERROR  17          // #AC Alignment Check
ISR_NO_ERROR    18          // #MC Machine Check
ISR_NO_ERROR    19          // #XM SIMD Floating-Point Exception
ISR_NO_ERROR    20          // #VE Virtualization Exception
ISR_WITH_ERROR  21          // #CP Control Protection Exception
ISR_NO_ERROR    22
ISR_NO_ERROR    23
ISR_NO_ERROR    24
ISR_NO_ERROR    25
ISR_NO_ERROR    26
ISR_NO_ERROR    27
ISR_NO_ERROR    28          // #HV Hypervisor Injection Exception
ISR_WITH_ERROR  29          // #VC VMM Communication Exception
ISR_WITH_ERROR  30          // #SX Security Exception
ISR_NO_ERROR    31

// Hardware IRQs (32..47) and remaining software/reserved interrupt vectors (48..255)
.altmacro
.set interruptVector, 32
.rept 224
    ISR_NO_ERROR %interruptVector
    .set interruptVector, interruptVector + 1
.endr
.noaltmacro

// Common entry/exit trampoline for all 256 interrupt vectors
isrCommonStub:
    // Save all 15 general-purpose registers (matches InterruptFrame field order)
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    // Pass pointer to InterruptFrame on the stack as first argument (System V AMD64 ABI: %rdi)
    movq %rsp, %rdi
    call dispatchInterrupt

    // Restore all 15 general-purpose registers
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax

    // Pop interruptVectorNumber and errorCode (2 * 8 = 16 bytes)
    addq $16, %rsp

    // Atomically restore RIP, CS, RFLAGS, RSP, SS and resume interrupted code
    iretq

// Export a table of pointers to all 256 stubs so C++ can populate the IDT in a clean loop
.section .rodata
.global isrStubTable
.align 8
isrStubTable:
.altmacro
.set interruptVector, 0
.rept 256
    ISR_STUB_ENTRY %interruptVector
    .set interruptVector, interruptVector + 1
.endr
.noaltmacro
